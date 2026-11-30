#pragma once
#include "../EntornVGI/EnemyFlight.h"
#include "../EntornVGI/VerificationPilot.h"
#include <cmath>

template<typename Check>
void checkFormationShapes(Check check) {
    using namespace galaga;
    std::array<bool, 3> openingShapes{};
    bool filled = true, ordered = true, distinct = true, reachable = true, repeatable = true;
    bool completeBlock = true;
    for (unsigned seed = 1; seed <= 36; ++seed) {
        Game3D wave, replay;
        wave.startRun(seed);
        replay.startRun(seed);
        openingShapes[static_cast<int>(wave.formationShape)] = true;
        std::array<bool, 3> block{};
        for (int sector = 1; sector <= 5; ++sector) {
            if (wave.stage == Stage::Combat) {
                const int n = wave.formationSide;
                filled &= wave.remaining() == n * n;
                block[static_cast<int>(wave.formationShape)] = true;
                repeatable &= wave.formationShape == replay.formationShape;
                for (int i = 0; i < wave.remaining(); ++i) {
                    const auto& e = wave.enemies[i];
                    filled &= e.row == i / n && e.column == i % n;
                    if (e.column > 0) ordered &= wave.enemies[i - 1].slot.x < e.slot.x;
                    if (e.row > 0) ordered &= wave.enemies[i - n].slot.y < e.slot.y;
                    if (wave.formationShape == FormationShape::Square) {
                        // Al mirar de frente, las naves de una columna se tapan.
                        ordered &= e.slot.x == wave.enemies[e.column].slot.x && e.slotZ == wave.enemies.front().slotZ;
                    }
                    const auto center = Game3D::FormationCenter;
                    reachable &= std::hypot(e.slot.x-center.x,e.slot.y-center.y,e.slotZ-center.z) <
                                 Game3D::FormationStrafeLimit + e.radius;
                }
                const auto& left = wave.enemies.front();
                const auto& middle = wave.enemies[n / 2];
                const auto& right = wave.enemies[n - 1];
                switch (wave.formationShape) {
                case FormationShape::Square: {
                    const float width = right.slot.x-left.slot.x;
                    const float depth = wave.enemies[(n-1)*n].slot.y-left.slot.y;
                    distinct &= left.slot.y==right.slot.y && std::abs(width-depth)<.001f;
                    break;
                }
                case FormationShape::Chevron: distinct &= left.slot.y==right.slot.y && middle.slot.y<left.slot.y; break;
                case FormationShape::Steps: distinct &= left.slot.y==wave.enemies[1].slot.y && left.slot.y<right.slot.y; break;
                }
            }
            wave.phase = replay.phase = Phase::Upgrade;
            wave.skipUpgrade();
            replay.skipUpgrade();
        }
        completeBlock &= std::all_of(block.begin(), block.end(), [](bool seen) { return seen; });
    }
    check(filled && ordered, "all cells of the square matrix are occupied, including interior rows and columns");
    check(distinct && reachable, "the square spans equally far across and back; arrow and steps retain distinct footprints");
    check(repeatable && completeBlock && std::all_of(openingShapes.begin(), openingShapes.end(), [](bool seen) { return seen; }),
          "each shape can open a run; a seed reproduces all three shapes across the first three combat sectors");
}

template<typename Check>
void runEnemyFlightChecks(Check check) {
    using namespace galaga;
    checkFormationShapes(check);
    Game3D game;
    game.startRun(1); // Un cuadrado de 4 × 4 en el primer sector Normal.
    game.respawn = 90.f; // Se observa una escuadra entera sin bajas por contacto.
    std::reverse(game.enemies.begin(), game.enemies.end());
    constexpr int side = 4;
    const auto flying = [](const Enemy& e) {
        return e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Returning;
    };
    const auto distance = [](flight::Point3 a, flight::Point3 b) {
        return std::hypot(std::hypot(a.x-b.x, a.y-b.y), a.z-b.z);
    };
    // Unir las posiciones evita saltos. Comparamos también las velocidades
    // a ambos lados de los empalmes para detectar un frenazo o un giro brusco.
    bool smooth = true, separated = true;
    const auto inspectRoute = [&](float flank, flight::Point3 target, bool depthColumn) {
        const auto path = flight::makeAttackRoute(flank, target, depthColumn);
        const flight::Point3 slot{2.f, 16.f, 1.5f};
        const auto point = [&](float t) {
            if (t < flight::DiveSeconds) return flight::divePosition(path, slot, t);
            return flight::returnPosition(path, slot, t-flight::DiveSeconds);
        };
        for (int knot = 0; knot <= 5; ++knot) {
            const float t = flight::JoinSeconds + knot*flight::LegSeconds;
            constexpr float h = .002f;
            const auto before = point(t-h), at = point(t), after = point(t+h);
            const flight::Point3 incoming{(at.x-before.x)/h, (at.y-before.y)/h, (at.z-before.z)/h};
            const flight::Point3 outgoing{(after.x-at.x)/h, (after.y-at.y)/h, (after.z-at.z)/h};
            smooth &= distance(incoming, outgoing) < .23f;
        }
        for (float t = flight::LaunchStagger; t <= 5*flight::LegSeconds; t += Game3D::Step) {
            separated &= distance(flight::columnPosition(path,t), flight::columnPosition(path,t-flight::LaunchStagger))
                         > 2*Game3D::EnemyHitRadius;
        }
    };
    for (float flank : {-1.f, 1.f}) {
        for (float x : {-Game3D::PlayerLimitX, 0.f, Game3D::PlayerLimitX}) {
            for (float z : {Game3D::PlayerMinZ, .7f, Game3D::PlayerMaxZ}) {
                inspectRoute(flank, {x,-4.f,z}, false);
                inspectRoute(flank, {x,-4.f,z}, true);
            }
        }
    }
    check(smooth, "velocity is continuous at the merge, dive, turn and split on both mirrored routes");
    check(separated, "successive hulls keep their clearance on the shared route at the corners of the playfield");
    // La cara de partida depende del piloto, aunque los puestos sigan fijos.
    // Medimos también la separación con las naves que permanecen en el bloque.
    for (int quarter=0; quarter<4; ++quarter) {
        Game3D approach;
        approach.startRun(1);
        Input rotate;
        rotate.orbitDragX = quarter*1.5707963f;
        rotate.orbitDragY = -approach.orbit.elevation;
        approach.update(rotate);
        approach.respawn=60.f;
        bool edge=true, clear=true, reunited=false;
        int warned=0;
        bool inFlight=false;
        for (int tick=0; tick<60*22 && !reunited; ++tick) {
            approach.update({});
            int active=0;
            for (const auto& e:approach.enemies) {
                if (e.phase==EnemyPhase::Warning) {
                    const bool rows = quarter%2==0;
                    const int expected = quarter==1 || quarter==2 ? side-1 : 0;
                    edge &= (rows ? e.row : e.column)==expected;
                    ++active;
                }
                if (!flying(e)) continue;
                inFlight=true;
                for (const auto& other:approach.enemies) {
                    if (other.phase!=EnemyPhase::Formation) continue;
                    clear &= distance({e.pos.x,e.pos.y,e.z},{other.pos.x,other.pos.y,other.z})>=e.radius+other.radius;
                }
            }
            warned=std::max(warned,active);
            reunited = inFlight && std::all_of(approach.enemies.begin(),approach.enemies.end(),
                [](const Enemy& e){ return e.phase==EnemyPhase::Formation; });
        }
        check(warned==side && edge && reunited, "the closest face launches as a complete line and docks from the same fixed block");
        check(clear,"the departing and returning line clears the hulls still in their cells");
    }
    for (int group = 0; group < 3; ++group) {
        std::array<int, side> departure{};
        std::vector<flight::Point3> leaderTrail;
        int sharedDiveSamples = 0, sharedReturnSamples = 0;
        bool selected = false, together = true, docked = false;
        for (int tick = 0; tick < 60*22 && !docked; ++tick) {
            game.update({});
            const int warned = static_cast<int>(std::count_if(game.enemies.begin(), game.enemies.end(),
                [](const Enemy& e) {return e.phase == EnemyPhase::Warning;}));
            if (warned == side && !selected) {
                bool edge = true;
                for (const auto& enemy : game.enemies) {
                    if (enemy.phase != EnemyPhase::Warning) continue;
                    edge &= group == 0 ? enemy.row == 0 : enemy.column == (group == 1 ? side-1 : 0);
                }
                check(edge, "one complete physical edge launches, starting with the lower row then both depth flanks");
                selected = true;
            }

            const auto leader = std::find_if(game.enemies.begin(), game.enemies.end(), [&](const Enemy& e) {
                return flying(e) && e.launchOrder == 0;
            });
            // Guardamos lo que ha hecho el líder en pantalla. En el pasillo
            // compartido cada seguidor debe pasar por esos mismos puntos XYZ.
            leaderTrail.push_back(leader == game.enemies.end() ? flight::Point3{} :
                                  flight::Point3{leader->pos.x, leader->pos.y, leader->z});
            for (const Enemy& enemy : game.enemies) {
                if (!flying(enemy)) continue;
                const int order = enemy.launchOrder;
                if (order < 0 || order >= side) { together = false; continue; }
                if (!departure[order]) departure[order] = tick;
                const bool commonDive = enemy.phase == EnemyPhase::Diving && enemy.timer > flight::JoinSeconds+.15f;
                const bool commonReturn = enemy.phase == EnemyPhase::Returning && enemy.timer < 2.4f;
                if (order == 0 || !(commonDive || commonReturn)) continue;
                const int earlier = tick - (departure[order] - departure[0]);
                together &= distance({enemy.pos.x, enemy.pos.y, enemy.z}, leaderTrail.at(earlier)) < .32f;
                if (commonDive) ++sharedDiveSamples;
                if (commonReturn) ++sharedReturnSamples;
            }
            docked = departure.back() && std::all_of(game.enemies.begin(), game.enemies.end(),
                [](const Enemy& e) {return e.phase == EnemyPhase::Formation;});
        }
        bool staggered = departure[0] > 0;
        for (int i = 1; i < side; ++i)
            staggered &= std::abs((departure[i]-departure[i-1])*Game3D::Step - flight::LaunchStagger) <= 1.1f*Game3D::Step;
        check(selected && staggered && docked, "the four ships depart one by one and all recover their assigned slots");
        check(together && sharedDiveSamples > 120 && sharedReturnSamples > 180,
              "followers trace the leader's recorded positions during both the dive and the return");
    }

    Game3D damaged;
    damaged.startRun(1);
    damaged.respawn = 60.f;
    damaged.enemies[1].alive = false;
    while (damaged.stageTime < 9.f && std::none_of(damaged.enemies.begin(), damaged.enemies.end(), flying))
        damaged.update({});
    const auto leader = std::find_if(damaged.enemies.begin(), damaged.enemies.end(), [&](const Enemy& e) {
        return e.alive && flying(e) && e.launchOrder == 0;
    });
    check(leader != damaged.enemies.end(), "a gap in the lower row still allows the other three ships to launch");
    const int leaderId = leader->id;
    Game3D intact = damaged;
    leader->alive = false;
    bool sameFlight = true, backInSlot = false;
    for (int tick = 0; tick < 60*12 && !backInSlot; ++tick) {
        damaged.update({});
        intact.update({});
        int docked = 0;
        for (std::size_t i = 0; i < damaged.enemies.size(); ++i) {
            const auto& wing = damaged.enemies[i];
            if (wing.id == leaderId || !wing.alive) continue;
            const auto& original = intact.enemies[i];
            sameFlight &= wing.phase == original.phase && wing.pos.x == original.pos.x &&
                          wing.pos.y == original.pos.y && wing.z == original.z;
            if (wing.row > 0) sameFlight &= wing.phase == EnemyPhase::Formation;
            if (wing.row == 0 && wing.phase == EnemyPhase::Formation) ++docked;
        }
        backInSlot = docked == 2;
    }
    check(sameFlight && backInSlot, "loss of the leader leaves the other ships' timetable and path intact");
}
