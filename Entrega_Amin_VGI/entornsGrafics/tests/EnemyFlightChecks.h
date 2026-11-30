#pragma once
#include "../EntornVGI/EnemyFlight.h"
#include "../EntornVGI/VerificationPilot.h"
#include <cmath>

template<typename Check>
void checkFormationShapes(Check check) {
    using namespace galaga;
    for (unsigned seed : {2u, 3u}) {
        Game3D wave;
        wave.selectDifficulty(Difficulty::Hard);
        wave.startRun(seed);
        const int columns = int(wave.enemies.size()) / 3;
        const Enemy& left = wave.enemies.front();
        const Enemy& middle = wave.enemies[columns / 2];
        const Enemy& right = wave.enemies[columns - 1];
        if (seed == 2)
            check(wave.formationShape == FormationShape::Chevron && left.slotZ == right.slotZ &&
                  middle.slotZ < left.slotZ && middle.slot.y < right.slot.y, "chevron wings sit higher and farther than the central tip");
        else
            check(wave.formationShape == FormationShape::Steps && left.slotZ == wave.enemies[1].slotZ &&
                  left.slotZ < middle.slotZ && middle.slotZ < right.slotZ && left.slot.y < right.slot.y,
                  "pairs of enemy columns occupy distinct steps in world height and depth");

        // Las bajas abren dos alturas de vanguardia. Invertimos además el
        // vector para detectar selecciones que dependan del orden de dibujo.
        wave.enemies[1].alive = false;
        std::reverse(wave.enemies.begin(), wave.enemies.end());
        wave.respawn = 20.f;
        int warned = 0;
        bool frontOnly = true, reachable = true, continuous = true;
        for (int tick = 0; tick < 60 * 13; ++tick) {
            wave.update({});
            int showingWarning = 0;
            for (const Enemy& e : wave.enemies) {
                if (!e.alive || e.timer < 0) continue;
                const float xy = std::hypot(e.pos.x - e.previous.x, e.pos.y - e.previous.y);
                continuous &= std::hypot(xy, e.z - e.previousZ) < .9f;
                if (e.phase == EnemyPhase::Formation || e.phase == EnemyPhase::Warning)
                    reachable &= std::abs(e.pos.x) <= Game3D::PlayerLimitX && e.z >= Game3D::PlayerMinZ && e.z <= Game3D::PlayerMaxZ;
                if (e.phase != EnemyPhase::Warning) continue;
                ++showingWarning;
                for (const Enemy& other : wave.enemies)
                    if (other.alive && other.column == e.column && other.slot.y < e.slot.y) frontOnly = false;
            }
            warned = std::max(warned, showingWarning);
        }
        check(frontOnly && warned == columns && continuous && reachable,
              "each column exposes its nearest surviving slot; new layouts remain reachable and continuous");

        Game3D flight;
        flight.startRun(seed);
        std::array<bool, 3> layoutsSeen{};
        for (int tick = 0; tick < 60 * 250 && flight.level < 6 && flight.phase != Phase::Defeat; ++tick) {
            if (flight.phase == Phase::Upgrade) {flight.chooseUpgrade(0); continue;}
            if (flight.stage == Stage::Combat) layoutsSeen[static_cast<int>(flight.formationShape)] = true;
            flight.selectWeapon(flight.stage == Stage::Boss ? 1 : 2);
            flight.update(verification::pilot(flight));
        }
        check(flight.level >= 6 && flight.health > 0 && std::all_of(layoutsSeen.begin(), layoutsSeen.end(), [](bool seen) {return seen;}),
              "ordinary controls clear rows, chevron and steps within the first five sectors");
    }
}

template<typename Check>
void runEnemyFlightChecks(Check check) {
    using namespace galaga;
    checkFormationShapes(check);
    // Simulamos una baja en la columna central antes de iniciar la primera
    // salida. Es la única columna en la que puede participar la segunda fila.
    Game3D game;
    game.startRun(18);
    // Apartamos al piloto de las colisiones para observar también el regreso.
    game.respawn = 30.f;
    game.enemies[1].alive = false;
    const int columns = 4;
    std::array<int, columns> departureTicks{};
    std::array<bool, 3> patterns{};
    std::array<bool, columns> returned{};
    bool correctFront = true, correctSalvos = true, reversedOrder = false;
    int lastBullet = -1, formationShots = 0, maximumGroup = 0;
    for (int tick = 1; tick <= 60 * 21; ++tick) {
        game.update({});
        int divers = 0;
        for (const Enemy& enemy : game.enemies) {
            if (!enemy.alive) continue;
            const float frontDepth = enemy.column == 1 ? 20.f : 15.f;
            if (enemy.phase == EnemyPhase::Warning || enemy.phase == EnemyPhase::Diving || enemy.phase == EnemyPhase::Returning)
                correctFront &= enemy.slot.y == frontDepth;
            if (enemy.phase == EnemyPhase::Diving) {
                ++divers;
                if (!departureTicks[enemy.column]) {
                    departureTicks[enemy.column] = tick;
                    patterns[static_cast<int>(enemy.pattern)] = true;
                }
            }
            if (enemy.slot.y == frontDepth && departureTicks[enemy.column] && enemy.phase == EnemyPhase::Formation)
                returned[enemy.column] = true;
            if (returned[enemy.column] && enemy.column == 3 && enemy.phase == EnemyPhase::Warning && enemy.launchOrder == 0)
                reversedOrder = true;
        }
        maximumGroup = std::max(maximumGroup, divers);
        for (const Bullet& shot : game.bullets) {
            if (shot.ally || shot.id <= lastBullet) continue;
            lastBullet = shot.id;
            for (const Enemy& enemy : game.enemies) {
                if (!enemy.alive || std::abs(enemy.pos.x - shot.previous.x) > .001f ||
                    std::abs(enemy.pos.y - shot.previous.y) > .001f || std::abs(enemy.z - shot.previousZ) > .001f) continue;
                if (enemy.phase == EnemyPhase::Formation || enemy.phase == EnemyPhase::Warning) {
                    ++formationShots;
                    correctSalvos &= enemy.slot.y == (enemy.column == 1 ? 20.f : 15.f);
                }
            }
        }
    }
    check(correctFront && maximumGroup == columns, "a missing vanguard ship promotes only the next ship in its own column");
    check(formationShots >= 2 && correctSalvos, "formation fire originates at the surviving front of each column");
    bool staggered = departureTicks[0] > 0;
    for (int i = 1; i < columns; ++i) {
        const int delay = departureTicks[i] - departureTicks[i - 1];
        staggered &= delay >= 17 && delay <= 19;
    }
    check(staggered, "the front peels away in order at 0.30-second intervals in the opening normal sector");
    check(patterns[0] && patterns[1] && patterns[2], "the same group flies both mirrored arcs and the crossing dive");
    check(std::all_of(returned.begin(), returned.end(), [](bool value) {return value;}) && reversedOrder,
          "every surviving diver docks and the next group launches from the opposite flank");

    Enemy diver;
    diver.start = {-1.f, -7.f};
    diver.startZ = -.5f;
    diver.pattern = DivePattern::RightArc;
    const flight::Point3 slot{3.75f, 15.f, -1.8f};
    const auto entry = flight::returnPosition(diver, slot, 0);
    const auto gate = flight::returnPosition(diver, slot, .75f);
    const auto dock = flight::returnPosition(diver, slot, 1);
    check(entry.x == diver.start.x && entry.y == diver.start.y && entry.z == diver.startZ &&
          gate.x == slot.x + 1.25f && gate.y == slot.y - 2.f && gate.z == slot.z + .5f &&
          dock.x == slot.x && dock.y == slot.y && dock.z == slot.z,
          "Catmull-Rom returns through the opening and finishes at the moving formation slot");
}
