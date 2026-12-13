#pragma once
#include "../EntornVGI/EnemyAim.h"

template <typename Check> void checkEnemyAim(Check check) {
    using namespace galaga;
    const FlightVector forward{0, -1, 0};
    check(enemyAim::facesTarget(forward, {4.0f, -10.0f, 0}) &&
              !enemyAim::facesTarget(forward, {4.4f, -10.0f, 0}) &&
              !enemyAim::facesTarget(forward, {0, -10.0f, 4.4f}) &&
              !enemyAim::facesTarget(forward, {0, 10.0f, 0}) && !enemyAim::facesTarget(forward, {0, 0, 0}),
          "the firing cone rejects lateral, high, rear and coincident targets");

    Enemy turning;
    turning.phase = EnemyPhase::Diving;
    turning.velocityX = 5.0f;
    turning.velocityZ = 5.0f;
    const FlightVector tangent{5.0f, 0, 5.0f};
    enemyAim::turnHull(turning, Game3D::Step, tangent);
    const bool smoothStart = turning.forward.y < -0.98f && turning.forward.x > 0 && turning.forward.z > 0;
    for (int tick = 0; tick < 60; ++tick) {
        enemyAim::turnHull(turning, Game3D::Step, tangent);
    }
    check(smoothStart && enemyAim::facesTarget(turning.forward, {5.0f, 0, 5.0f}) &&
              std::abs(turning.forward.x - std::sqrt(0.5f)) < 0.001f &&
              std::abs(turning.forward.z - std::sqrt(0.5f)) < 0.001f,
          "the hull turns smoothly toward the three-dimensional tangent of the dive");

    Enemy looping;
    bool inverted = false, continuous = true;
    for (int degree = 1; degree <= 360; ++degree) {
        const float angle = degree * 0.01745329252f;
        const auto previousRoof = looping.hullUp;
        enemyAim::turnHull(looping, Game3D::Step, {0, -std::cos(angle), std::sin(angle)});
        const auto roof = looping.hullUp;
        continuous &= previousRoof.x * roof.x + previousRoof.y * roof.y + previousRoof.z * roof.z > 0.999f;
        if (degree == 180) {
            inverted = looping.forward.y > 0.999f && roof.z < -0.999f;
        }
    }
    check(inverted && continuous && looping.hullUp.z > 0.999f,
          "enemy hull follows a complete vertical loop without flipping its roof at either pole");

    // Dos cascos alineados con el piloto. La nave tapada va primero en el
    // vector, por lo que solo la geometría puede impedir que dispare.
    const auto firstShotFrom = [](Game3D test, int expectedIndex) {
        for (int tick = 0; tick < 60 * 4; ++tick) {
            test.update({});
            if (test.bullets.empty()) {
                continue;
            }
            const auto& ship = test.enemies[expectedIndex];
            const auto nose = enemyAim::muzzle(ship);
            const auto& shot = test.bullets.front();
            return test.bullets.size() == 1 && !shot.ally &&
                   std::hypot(shot.previous.x - nose.x, shot.previous.y - nose.y, shot.previousZ - nose.z) <
                       0.001f &&
                   enemyAim::facesTarget(ship.forward, {shot.velocityX, shot.forwardSpeed(), shot.velocityZ});
        }
        return false;
    };
    bool screensWork = true, innerShipFires = true, fixed = true, tracked = true, gradual = true;
    for (float angle : {0.0f, 1.5707963f, 3.1415926f, -1.5707963f}) {
        Game3D game;
        game.startRun(1);
        for (auto& e : game.enemies) {
            e.phase = EnemyPhase::Formation;
            e.timer = 0;
            e.pos = e.previous = e.slot;
            e.z = e.previousZ = e.slotZ;
        }
        Input look;
        look.orbitYaw = angle;
        look.orbitPitch = -game.orbit.elevation;
        game.update(look);
        // Los cascos que miraban a −Y deben tardar varios pasos en girar 180°.
        if (angle > 3.0f) {
            gradual &= game.enemies.front().forward.y < -0.95f;
        }
        for (int tick = 0; tick < 90; ++tick) {
            game.update({});
        }
        for (const auto& e : game.enemies) {
            fixed &= e.pos.x == e.slot.x && e.pos.y == e.slot.y && e.z == e.slotZ;
            const FlightVector bearing{game.player.x - e.pos.x, game.player.y - e.pos.y, game.playerZ - e.z};
            const float dot = e.forward.x * bearing.x + e.forward.y * bearing.y + e.forward.z * bearing.z;
            tracked &= dot > 0.999f * std::hypot(bearing.x, bearing.y, bearing.z);
        }
        const auto axis = game.shipAxes().forward;
        game.enemies.resize(2);
        for (int i = 0; i < 2; ++i) {
            auto& e = game.enemies[i];
            const float depth = i == 0 ? 2.0f : -2.0f;
            auto center = Game3D::FormationCenter;
            e.pos = e.previous = e.slot = {center.x + axis.x * depth, center.y + axis.y * depth};
            e.z = e.previousZ = e.slotZ = center.z + axis.z * depth;
            e.row = i;
            e.column = 0;
        }
        screensWork &= firstShotFrom(game, 1);
        game.enemies[1].alive = false;
        innerShipFires &= firstShotFrom(game, 0);
    }
    check(fixed && tracked && gradual,
          "stationary hulls independently turn toward front, flank and rear observers");
    check(screensWork, "a hull screening another blocks its volley from any cardinal side of the block");
    check(innerShipFires, "destroying the screen exposes the inside shooter from each of the four bearings");

    // Sobre una diagonal 3D el morro, el proyectil y la obstrucción deben
    // medirse en el mundo. Una nave situada más allá del piloto no tapa el tiro.
    Enemy shooter, shield;
    shooter.id = 10;
    shield.id = 11;
    shooter.forward = {0.6f, 0, 0.8f};
    const auto muzzle = enemyAim::muzzle(shooter);
    const FlightVector target{muzzle.x + 6.0f, muzzle.y, muzzle.z + 8.0f};
    auto blockedAt = [&](float forward, float side) {
        shield.pos = {muzzle.x + 0.6f * forward, muzzle.y + side};
        shield.z = muzzle.z + 0.8f * forward;
        return !enemyAim::clearShot(shooter, target, {shooter, shield});
    };
    check(blockedAt(5.0f, 0.85f) && !blockedAt(5.0f, 1.05f) && !blockedAt(-2.0f, 0.0f) &&
              !blockedAt(12.0f, 0.0f),
          "an oblique friendly hull only blocks the finite muzzle-to-pilot segment, including the projectile "
          "radius");

    Game3D battle;
    battle.startRun(18);
    battle.respawn = 50.0f; // Poder observar varias pasadas sin perder al piloto.
    int newestShot = -1, diveShots = 0;
    bool allFacedPlayer = true;
    for (int tick = 0; tick < 44 * 60; ++tick) {
        battle.update({});
        for (const auto& shot : battle.bullets) {
            if (shot.ally || shot.id <= newestShot) {
                continue;
            }
            newestShot = shot.id;
            auto firingEnemy =
                std::find_if(battle.enemies.begin(), battle.enemies.end(), [&](const Enemy& e) {
                    const auto nose = enemyAim::muzzle(e);
                    return std::hypot(nose.x - shot.previous.x, nose.y - shot.previous.y,
                                      nose.z - shot.previousZ) < 0.001f;
                });
            if (firingEnemy == battle.enemies.end()) {
                allFacedPlayer = false;
                continue;
            }
            if (firingEnemy->phase == EnemyPhase::Diving) {
                ++diveShots;
            }
            allFacedPlayer &=
                enemyAim::facesTarget(firingEnemy->forward, {shot.velocityX, shot.velocityY, shot.velocityZ});
        }
    }
    check(diveShots > 0 && allFacedPlayer,
          "every live volley, including the diving battalion, comes from a hull facing the pilot");
}
