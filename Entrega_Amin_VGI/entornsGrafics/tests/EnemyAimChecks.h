#pragma once
#include "../EntornVGI/EnemyAim.h"

template<typename Check>
void checkEnemyAim(Check check) {
    using namespace galaga;
    const FlightVector forward{0, -1, 0};
    check(enemyAim::facesTarget(forward, {4.f, -10.f, 0}) &&
          !enemyAim::facesTarget(forward, {4.4f, -10.f, 0}) &&
          !enemyAim::facesTarget(forward, {0, -10.f, 4.4f}) &&
          !enemyAim::facesTarget(forward, {0, 10.f, 0}) &&
          !enemyAim::facesTarget(forward, {0, 0, 0}),
          "the firing cone rejects lateral, high, rear and coincident targets");

    Enemy turning;
    turning.phase = EnemyPhase::Diving;
    turning.velocityX = 5.f;
    turning.velocityZ = 5.f;
    enemyAim::turnHull(turning, Game3D::Step);
    const bool smoothStart = turning.forward.y < -.98f && turning.forward.x > 0 && turning.forward.z > 0;
    for (int tick = 0; tick < 60; ++tick) enemyAim::turnHull(turning, Game3D::Step);
    check(smoothStart && enemyAim::facesTarget(turning.forward, {5.f, 0, 5.f}) &&
          std::abs(turning.forward.x - std::sqrt(.5f)) < .001f &&
          std::abs(turning.forward.z - std::sqrt(.5f)) < .001f,
          "the hull turns smoothly toward the three-dimensional tangent of the dive");

    Game3D game;
    game.startRun(81);
    game.enemies.clear();
    auto addShip = [&](int row, int column, float x, float y, float z) {
        Enemy enemy;
        enemy.id = 100 + static_cast<int>(game.enemies.size());
        enemy.phase = EnemyPhase::Formation;
        enemy.row = row;
        enemy.column = column;
        enemy.pos = enemy.previous = enemy.slot = {x, y};
        enemy.z = enemy.previousZ = enemy.slotZ = z;
        game.enemies.push_back(enemy);
    };
    // La primera delantera ve al piloto de costado y la segunda, demasiado abajo.
    // La tercera nave está tapada y la cuarta sí tiene tiro.
    addShip(0, 0, 7.f, 4.f, 0.f);
    addShip(0, 1, 0.f, 3.f, 4.6f);
    addShip(1, 1, 0.f, 14.f, 0.f);
    addShip(0, 2, -2.f, 14.f, 0.f);
    Game3D promoted = game;
    promoted.enemies[1].alive = false;

    auto firstShotFrom = [](Game3D& test, int expected) {
        for (int tick = 0; tick < 60 * 4; ++tick) {
            test.update({});
            if (test.bullets.empty()) continue;
            const Enemy& enemy = test.enemies[expected];
            const auto nose = enemyAim::muzzle(enemy);
            const auto& shot = test.bullets.front();
            return test.bullets.size() == 1 && !shot.ally &&
                std::hypot(shot.previous.x - nose.x, shot.previous.y - nose.y, shot.previousZ - nose.z) < .001f &&
                nose.y < enemy.pos.y - .7f &&
                enemyAim::facesTarget(enemy.forward, {shot.velocityX, shot.velocityY, shot.velocityZ});
        }
        return false;
    };
    check(firstShotFrom(game, 3), "a formation volley skips off-angle ships and a screened ship and leaves the exposed ship's nose");
    check(firstShotFrom(promoted, 2), "after the screen is destroyed the facing ship behind it can fire");

    Game3D battle;
    battle.startRun(18);
    battle.respawn = 50.f; // Poder observar varias pasadas sin perder al piloto.
    int newestShot = -1, diveShots = 0;
    bool allFacedPlayer = true;
    for (int tick = 0; tick < 44 * 60; ++tick) {
        battle.update({});
        for (const auto& shot : battle.bullets) {
            if (shot.ally || shot.id <= newestShot) continue;
            newestShot = shot.id;
            auto shooter = std::find_if(battle.enemies.begin(), battle.enemies.end(), [&](const Enemy& e) {
                const auto nose = enemyAim::muzzle(e);
                return std::hypot(nose.x - shot.previous.x, nose.y - shot.previous.y, nose.z - shot.previousZ) < .001f;
            });
            if (shooter == battle.enemies.end()) { allFacedPlayer = false; continue; }
            if (shooter->phase == EnemyPhase::Diving) ++diveShots;
            allFacedPlayer &= enemyAim::facesTarget(shooter->forward, {shot.velocityX, shot.velocityY, shot.velocityZ});
        }
    }
    check(diveShots > 0 && allFacedPlayer, "every live volley, including the diving battalion, comes from a hull facing the pilot");
}
