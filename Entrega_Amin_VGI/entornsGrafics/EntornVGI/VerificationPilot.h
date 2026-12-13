#pragma once
#include "Game3D.h"
#include <cmath>

namespace galaga::verification {
// La posición libre se deduce de las rocas visibles en la pared.
inline Vec2 openingAt(const Game3D& game, float wallY, int* clearCells = nullptr) {
    std::vector<float> xs, zs;
    for (const auto& obstacle : game.obstacles) {
        if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > 0.1f) {
            continue;
        }
        if (std::none_of(xs.begin(), xs.end(),
                         [&](float x) { return std::abs(x - obstacle.pos.x) < 0.01f; })) {
            xs.push_back(obstacle.pos.x);
        }
        if (std::none_of(zs.begin(), zs.end(), [&](float z) { return std::abs(z - obstacle.z) < 0.01f; })) {
            zs.push_back(obstacle.z);
        }
    }
    Vec2 target{game.player.x, game.playerZ};
    float bestDistance = 1e9f;
    for (float z : zs) {
        for (float x : xs) {
            bool free = true;
            for (const auto& obstacle : game.obstacles) {
                if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > 0.1f) {
                    continue;
                }
                const float dx = x - obstacle.pos.x, dz = z - obstacle.z;
                const float radius = obstacle.radius + Game3D::PlayerRadius + 0.15f;
                if (dx * dx + dz * dz < radius * radius) {
                    free = false;
                }
            }
            const float dx = x - game.player.x, dz = z - game.playerZ;
            const float distance = dx * dx + dz * dz;
            if (free && clearCells) {
                ++*clearCells;
            }
            if (free && distance < bestDistance) {
                bestDistance = distance;
                target = {x, z};
            }
        }
    }
    return target;
}

// El piloto de pruebas compara las nueve combinaciones del teclado. Proyecta
// solo medio segundo: la velocidad de un enemigo cambia durante el picado.
inline Vec2 dodge(const Game3D& game, Vec2 preferred) {
    Vec2 best = preferred;
    float bestCost = 1e9f;
    const float speed = std::min(9.5f, 6.0f * (1.0f + 0.08f * game.modulePower(ModuleType::Engine)));
    const auto axes = game.shipAxes();
    const bool block = game.formationOrbit();
    const Vec2 start = block ? game.formationOffset : Vec2{game.player.x, game.playerZ};
    const float limitX = block ? Game3D::FormationStrafeLimit : Game3D::PlayerLimitX;
    const float minZ = block ? -Game3D::FormationStrafeLimit : Game3D::PlayerMinZ;
    const float maxZ = block ? Game3D::FormationStrafeLimit : Game3D::PlayerMaxZ;
    for (int x = -1; x <= 1; ++x) {
        for (int z = -1; z <= 1; ++z) {
            const float length = std::max(1.0f, std::hypot(float(x), float(z)));
            float cost = std::abs(x - preferred.x) + std::abs(z - preferred.y);
            auto avoid = [&](Vec2 position, float height, float vx, float vy, float vz, float clearance) {
                const auto offset = axes.toLocal(position.x - game.player.x, position.y - game.player.y,
                                                 height - game.playerZ);
                const auto velocity = axes.toLocal(vx, vy, vz);
                for (int sample = 1; sample <= 5; ++sample) {
                    const float t = sample * 0.12f;
                    const float dy = offset.y + velocity.y * t;
                    if (std::abs(dy) >= clearance) {
                        continue;
                    }
                    const float px = std::clamp(start.x + x * speed * t / length, -limitX, limitX) - start.x;
                    const float pz = std::clamp(start.y + z * speed * t / length, minZ, maxZ) - start.y;
                    const float dx = px - (offset.x + velocity.x * t);
                    const float dz = pz - (offset.z + velocity.z * t);
                    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                    cost += 16.0f * std::max(0.0f, clearance - distance);
                }
            };
            for (const auto& b : game.bullets) {
                if (b.alive && !b.ally) {
                    avoid(b.pos, b.z, b.velocityX, b.forwardSpeed(), b.velocityZ, 1.3f);
                }
            }
            for (const auto& e : game.enemies) {
                if (e.alive && (e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Returning)) {
                    avoid(e.pos, e.z, e.velocityX, e.velocityY, e.velocityZ, 2.1f);
                }
            }
            if (cost < bestCost) {
                bestCost = cost;
                best = {float(x), float(z)};
            }
        }
    }
    return best;
}

inline float lateralControl(const Game3D& game, float gap) {
    const float v = game.flightVelocity.x;
    const float stopping = 0.5f * v * v * Game3D::LateralBrakeTime / game.flightSpeedLimit() +
                           std::abs(v) * Game3D::Step + 0.045f;
    if (std::abs(v) > 0.001f && (gap * v <= 0.0f || std::abs(gap) <= stopping)) {
        return v > 0.0f ? -1.0f : 1.0f;
    }
    return float(gap > 0.055f) - float(gap < -0.055f);
}

inline Input pilot(const Game3D& game) {
    if (game.orbitalFight()) {
        Input orbit;
        orbit.fire = orbit.special = true;
        const auto& wave = game.bossWave;
        const float latitude = game.orbit.elevation;
        if (wave.phase != BossWavePhase::Rest &&
            wave.dangerous(latitude, game.orbit.radius, Game3D::PlayerRadius + 0.2f)) {
            // En el cinturón se sale hacia el polo más cercano. Cuando atacan
            // los casquetes se regresa al ecuador. El azimut esquiva las salvas.
            const float north =
                (wave.pattern == BossWavePattern::EquatorialBelt) == (latitude >= 0) ? 1.0f : -1.0f;
            const auto axes = game.shipAxes();
            const float horizontal = axes.right.z * north, vertical = axes.up.z * north;
            orbit.right = horizontal > 0.4f * std::abs(vertical);
            orbit.left = -horizontal > 0.4f * std::abs(vertical);
            orbit.up = vertical > 0.4f * std::abs(horizontal);
            orbit.down = -vertical > 0.4f * std::abs(horizontal);
            if (std::hypot(horizontal, vertical) < 0.001f) {
                orbit.up = true;
            }
        } else if (wave.phase == BossWavePhase::Rest) {
            const auto axes = game.shipAxes();
            const float ca = std::cos(game.orbit.azimuth), sa = std::sin(game.orbit.azimuth);
            const auto east = axes.toLocal(ca, sa, 0);
            orbit.right = east.x > 0.4f * std::abs(east.z);
            orbit.left = -east.x > 0.4f * std::abs(east.z);
            orbit.up = east.z > 0.4f * std::abs(east.x);
            orbit.down = -east.z > 0.4f * std::abs(east.x);
        }
        if (!orbit.left && !orbit.right) {
            orbit.left = game.flightVelocity.x > 0.001f;
            orbit.right = game.flightVelocity.x < -0.001f;
        }
        return orbit;
    }
    Vec2 gap{};
    if (game.stage == Stage::Evasion) {
        float nearestY = 1e9f;
        for (const auto& obstacle : game.obstacles) {
            if (obstacle.alive && obstacle.pos.y > game.player.y - obstacle.radius - Game3D::PlayerRadius) {
                nearestY = std::min(nearestY, obstacle.pos.y);
            }
        }
        const Vec2 opening = openingAt(game, nearestY);
        gap = {opening.x - game.player.x, opening.y - game.playerZ};
    } else {
        float closest = 1e9f;
        const auto axes = game.shipAxes();
        for (const auto& enemy : game.enemies) {
            if (!enemy.alive || enemy.timer < 0 || enemy.phase == EnemyPhase::Entering ||
                enemy.phase == EnemyPhase::Returning) {
                continue;
            }
            const auto local = axes.toLocal(enemy.pos.x - game.player.x, enemy.pos.y - game.player.y,
                                            enemy.z - game.playerZ);
            if (local.y < 0.0f) {
                continue;
            }
            const auto velocity = axes.toLocal(enemy.velocityX, enemy.velocityY, enemy.velocityZ);
            const float timeToTarget = local.y / Game3D::PlayerShotSpeed;
            const float dx = local.x + velocity.x * timeToTarget, dz = local.z + velocity.z * timeToTarget;
            float distance = dx * dx + dz * dz;
            if (enemy.phase == EnemyPhase::Diving) {
                distance += 30;
            }
            if (distance < closest) {
                closest = distance;
                gap = {dx, dz};
            }
        }
    }
    auto axis = [](float gap) { return float(gap > 0.07f) - float(gap < -0.07f); };
    Vec2 direction{axis(gap.x), axis(gap.y)};
    if (game.stage != Stage::Evasion) {
        direction = dodge(game, direction);
    }
    if (direction.x == axis(gap.x)) {
        direction.x = lateralControl(game, gap.x);
    } else if (direction.x == 0) {
        direction.x = lateralControl(game, 0.0f);
    }
    Input steer{direction.x < 0, direction.x > 0, game.stage != Stage::Evasion,
                direction.y > 0, direction.y < 0, game.stage == Stage::Boss};
    // El piloto da toques a la flecha derecha mientras esquiva con WASD.
    const auto tick = std::lround(game.stageTime / Game3D::Step);
    if (game.formationOrbit() && tick % 7 == 0) {
        steer.orbitSteer.x = 1.0f;
    }
    return steer;
}

}
