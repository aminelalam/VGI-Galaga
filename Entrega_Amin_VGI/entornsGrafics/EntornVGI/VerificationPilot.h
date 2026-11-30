#pragma once
#include "Game3D.h"
#include <cmath>

namespace galaga::verification {
// La posición libre se deduce de las rocas visibles en la pared.
inline Vec2 openingAt(const Game3D& game, float wallY, int* clearCells = nullptr) {
    std::vector<float> xs, zs;
    for (const auto& obstacle : game.obstacles) {
        if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > .1f) continue;
        if (std::none_of(xs.begin(), xs.end(), [&](float x) { return std::abs(x - obstacle.pos.x) < .01f; })) xs.push_back(obstacle.pos.x);
        if (std::none_of(zs.begin(), zs.end(), [&](float z) { return std::abs(z - obstacle.z) < .01f; })) zs.push_back(obstacle.z);
    }
    Vec2 target{game.player.x, game.playerZ};
    float bestDistance = 1e9f;
    for (float z : zs) {
        for (float x : xs) {
            bool free = true;
            for (const auto& obstacle : game.obstacles) {
                if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > .1f) continue;
                const float dx = x - obstacle.pos.x, dz = z - obstacle.z;
                const float radius = obstacle.radius + Game3D::PlayerRadius + .15f;
                if (dx * dx + dz * dz < radius * radius) free = false;
            }
            const float dx = x - game.player.x, dz = z - game.playerZ;
            const float distance = dx * dx + dz * dz;
            if (free && clearCells) ++*clearCells;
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
    const float speed = std::min(9.5f, 6.f * (1.f + .08f * game.modulePower(ModuleType::Engine)));
    for (int x = -1; x <= 1; ++x) {
        for (int z = -1; z <= 1; ++z) {
            const float length = std::max(1.f, std::hypot(float(x), float(z)));
            float cost = std::abs(x - preferred.x) + std::abs(z - preferred.y);
            auto avoid = [&](Vec2 position, float height, float vx, float vy, float vz, float clearance) {
                for (int sample = 1; sample <= 5; ++sample) {
                    const float t = sample * .12f;
                    const float dy = game.player.y - (position.y + vy * t);
                    if (std::abs(dy) >= clearance) continue;
                    const float px = std::clamp(game.player.x + x * speed * t / length,
                                                -Game3D::PlayerLimitX, Game3D::PlayerLimitX);
                    const float pz = std::clamp(game.playerZ + z * speed * t / length,
                                                Game3D::PlayerMinZ, Game3D::PlayerMaxZ);
                    const float dx = px - (position.x + vx * t);
                    const float dz = pz - (height + vz * t);
                    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                    cost += 16.f * std::max(0.f, clearance - distance);
                }
            };
            for (const auto& b : game.bullets) {
                if (b.alive && !b.ally)
                    avoid(b.pos, b.z, b.velocityX, b.forwardSpeed(), b.velocityZ, 1.3f);
            }
            for (const auto& e : game.enemies) {
                if (e.alive && (e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Returning))
                    avoid(e.pos, e.z, e.velocityX, e.velocityY, e.velocityZ, 2.1f);
            }
            if (cost < bestCost) {
                bestCost = cost;
                best = {float(x), float(z)};
            }
        }
    }
    return best;
}

inline Input pilot(const Game3D& game) {
    if (game.orbitalFight()) {
        Input orbit;
        orbit.fire = orbit.special = true;
        const auto& wave = game.bossWave;
        const float latitude = game.orbit.elevation;
        if (wave.phase != BossWavePhase::Rest &&
            wave.dangerous(latitude, game.orbit.radius, Game3D::PlayerRadius + .2f)) {
            // En el cinturón se sale hacia el polo más cercano. Cuando atacan
            // los casquetes se regresa al ecuador. El azimut esquiva las salvas.
            orbit.up = wave.pattern == BossWavePattern::EquatorialBelt ? latitude >= 0 : latitude < 0;
            orbit.down = !orbit.up;
        } else orbit.right = true;
        return orbit;
    }
    float targetX = game.player.x, targetZ = game.playerZ;
    if (game.stage == Stage::Evasion) {
        float nearestY = 1e9f;
        for (const auto& obstacle : game.obstacles)
            if (obstacle.alive && obstacle.pos.y > game.player.y - obstacle.radius - Game3D::PlayerRadius)
                nearestY = std::min(nearestY, obstacle.pos.y);
        const Vec2 opening = openingAt(game, nearestY);
        targetX = opening.x;
        targetZ = opening.y;
    } else {
        float closest = 1e9f;
        for (const auto& enemy : game.enemies) {
            if (!enemy.alive || enemy.timer < 0 || enemy.phase == EnemyPhase::Entering || enemy.phase == EnemyPhase::Returning) continue;
            const float flight = std::max(0.f, (enemy.pos.y - game.player.y) / Game3D::PlayerShotSpeed);
            const float x = enemy.pos.x + enemy.velocityX * flight;
            const float z = enemy.z + enemy.velocityZ * flight;
            const float dx = x - game.player.x, dz = z - game.playerZ;
            float distance = dx * dx + dz * dz;
            if (enemy.phase == EnemyPhase::Diving) distance += 30;
            if (distance < closest) {
                closest = distance;
                targetX = std::clamp(x, -Game3D::PlayerLimitX, Game3D::PlayerLimitX);
                targetZ = std::clamp(z, Game3D::PlayerMinZ, Game3D::PlayerMaxZ);
            }
        }
    }
    auto axis = [](float gap) { return float(gap > .07f) - float(gap < -.07f); };
    Vec2 direction{axis(targetX - game.player.x), axis(targetZ - game.playerZ)};
    if (game.stage != Stage::Evasion) direction = dodge(game, direction);
    return {direction.x < 0, direction.x > 0, game.stage != Stage::Evasion,
            direction.y > 0, direction.y < 0, game.stage == Stage::Boss};
}

}
