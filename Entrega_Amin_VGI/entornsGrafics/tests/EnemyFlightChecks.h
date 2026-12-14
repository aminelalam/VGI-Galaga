#pragma once
#include "../EntornVGI/EnemyFlight.h"
#include "../EntornVGI/VerificationPilot.h"
#include <cmath>

template <typename Check> void checkFormationShapes(Check check) {
    using namespace galaga;
    constexpr std::array<FormationShape, 5> shapes{FormationShape::Square, FormationShape::Prism,
                                                   FormationShape::Pyramid, FormationShape::Chevron,
                                                   FormationShape::Steps};
    constexpr std::array<std::array<int, 3>, 5> normalLayers{
        {{25, 0, 0}, {16, 4, 16}, {25, 8, 1}, {25, 0, 0}, {25, 0, 0}}};
    constexpr std::array<std::array<int, 3>, 5> hardLayers{
        {{36, 0, 0}, {20, 4, 20}, {36, 12, 4}, {36, 0, 0}, {36, 0, 0}}};
    std::array<bool, 3> openingShapes{};
    bool filled = true, distinct = true, reachable = true, repeatable = true;
    bool completeBlock = true;
    for (unsigned seed = 1; seed <= 36; ++seed) {
        Game3D wave, replay, hard;
        wave.startRun(seed);
        replay.startRun(seed);
        hard.selectDifficulty(Difficulty::Hard);
        hard.startRun(seed);
        const auto shapeIndex = [&](FormationShape shape) {
            return static_cast<std::size_t>(std::find(shapes.begin(), shapes.end(), shape) - shapes.begin());
        };
        openingShapes.at(shapeIndex(wave.formationShape)) = true;
        std::array<bool, shapes.size()> block{};
        for (int sector = 1; sector <= 9; ++sector) {
            if (wave.stage == Stage::Combat) {
                const auto index = shapeIndex(wave.formationShape);
                block.at(index) = true;
                repeatable &= wave.formationShape == replay.formationShape &&
                              wave.formationShape == hard.formationShape;
                for (const Game3D* game : {&wave, &hard}) {
                    const int n = game->formationSide;
                    std::array<int, 3> layers{};
                    bool occupied[3][6][6]{};
                    for (const auto& e : game->enemies) {
                        ++layers.at(e.layer);
                        filled &= !occupied[e.layer][e.row][e.column];
                        occupied[e.layer][e.row][e.column] = true;
                        const auto center = Game3D::FormationCenter;
                        const int inset = std::min({e.row, e.column, n - 1 - e.row, n - 1 - e.column});
                        if (wave.formationShape == FormationShape::Prism) {
                            distinct &=
                                inset == 0 && (e.layer != 1 || ((e.row == 0 || e.row == n - 1) &&
                                                                (e.column == 0 || e.column == n - 1)));
                        }
                        if (wave.formationShape == FormationShape::Pyramid && e.layer > 0) {
                            distinct &= inset == e.layer;
                        }
                        if (index < 3) {
                            const float height =
                                index == 0 ? center.z : center.z + (e.layer - 1) * flight::LayerSpacing;
                            distinct &= e.slotZ == height;
                        }
                        reachable &= std::hypot(e.slot.x - center.x, e.slot.y - center.y,
                                                e.slotZ - center.z) < Game3D::FormationStrafeLimit + e.radius;
                    }
                    const auto& firstRow = game->enemies;
                    if (game->formationShape == FormationShape::Chevron) {
                        distinct &= firstRow.front().slot.y == firstRow[n - 1].slot.y &&
                                    firstRow[n / 2].slot.y < firstRow.front().slot.y;
                    }
                    if (game->formationShape == FormationShape::Steps) {
                        distinct &= firstRow.front().slot.y == firstRow[1].slot.y &&
                                    firstRow[n - 1].slot.y > firstRow.front().slot.y;
                    }
                    filled &= layers == (game == &wave ? normalLayers.at(index) : hardLayers.at(index));
                }
            }
            wave.phase = replay.phase = hard.phase = Phase::Upgrade;
            wave.skipUpgrade();
            replay.skipUpgrade();
            hard.skipUpgrade();
        }
        completeBlock &= std::all_of(block.begin(), block.end(), [](bool seen) { return seen; });
    }
    check(filled, "each difficulty fills the expected number of unique slots per layer");
    check(
        distinct && reachable,
        "the square is flat, the prism is hollow and the pyramid narrows through distinct, reachable layers");
    check(repeatable && completeBlock &&
              std::all_of(openingShapes.begin(), openingShapes.end(), [](bool seen) { return seen; }),
          "the square and both volumes can open a run, with the chevron and steps closing the seeded "
          "five-combat rotation");
}

template <typename Check> void checkPolarAttacks(Check check) {
    using namespace galaga;
    const auto center = Game3D::FormationCenter;
    const FlightVector demo{2.664406f, 2.601273f, 24.293726f};
    const auto demoFace = flight::attackFace(demo, 0, true);
    check(demoFace.y == -1 && demoFace.z == 0,
          "the oblique prism example still launches towards minus Y");

    bool directions = true, smooth = true, selection = true, takeoff = true;
    for (int sign : {-1, 1}) {
        const FlightVector pole{center.x, center.y, center.z + sign * Game3D::FormationMinRadius};
        directions &= flight::attackFace(pole, 0, true).z == sign &&
                      flight::attackFace(pole, 1, true).x == 1 &&
                      flight::attackFace(pole, 2, true).x == -1 &&
                      flight::attackFace(pole, 0, false).z == 0;
        const auto route = flight::makeBlockRoute(pole, 0, false, true, sign * flight::LayerSpacing);
        const FlightVector slot{center.x, center.y - flight::FormationHalfWidth, sign * flight::LayerSpacing};
        for (int gate : {1, 6}) {
            const auto v = flight::gateVelocity(route, gate);
            const float direction = gate == 1 ? -1.0f : 1.0f;
            const auto h = flight::coordinates(flight::dockingHandle(route, gate, direction, 4.0f));
            const auto g = flight::coordinates(route.points[gate]);
            const auto bezierV = direction * 4.0f * (h - g) / flight::JoinSeconds;
            smooth &= v.x == 0 && v.y == 0 && v.z * sign * direction < 0 &&
                      glm::distance(v, bezierV) < 0.0001f;
        }
        const auto target = flight::divePosition(route, slot, flight::DiveSeconds, true);
        const auto dock = flight::returnPosition(route, slot, flight::ReturnSeconds, true);
        smooth &= glm::distance(flight::coordinates(target), flight::coordinates(pole)) < 0.0001f &&
                  glm::distance(flight::coordinates(dock), flight::coordinates(slot)) < 0.0001f;

        for (bool removeOuter : {false, true}) {
            Game3D game;
            game.startRun(2);
            game.invulnerable = 60.0f; // Durante la reaparición el piloto no actualiza la órbita.
            game.orbit = BossOrbit{0.0f, sign * BossOrbit::MaxElevation, Game3D::FormationMinRadius};
            const int outerLayer = 1 + sign;
            if (removeOuter) {
                for (auto& e : game.enemies) {
                    if (e.layer == outerLayer) {
                        e.alive = false;
                    }
                }
            }
            std::reverse(game.enemies.begin(), game.enemies.end());
            int warned = 0;
            for (int tick = 0; tick < 600 && warned == 0; ++tick) {
                game.update({});
                for (const auto& e : game.enemies) {
                    if (e.phase == EnemyPhase::Warning) {
                        ++warned;
                        selection &= e.row == 0 && e.layer == (removeOuter ? 1 : outerLayer);
                    }
                }
            }
            selection &= warned == (removeOuter ? 2 : 5);
            // Mover al piloto después del aviso no debe cambiar la cara de lanzamiento.
            game.orbit = BossOrbit{0.0f, 0.0f, Game3D::FormationMinRadius};
            bool flew = false;
            for (int tick = 0; tick < 180 && !flew; ++tick) {
                game.update({});
                for (const auto& e : game.enemies) {
                    if (e.phase == EnemyPhase::Diving && e.timer >= 0.12f) {
                        const float rise = sign * (e.z - e.slotZ);
                        takeoff &= rise > 0.0f && rise > std::hypot(e.pos.x - e.slot.x, e.pos.y - e.slot.y);
                        flew = true;
                    }
                }
            }
            takeoff &= flew;
        }
    }
    check(directions, "both poles use Z only for frontal attacks on formations with layers");
    check(selection, "the outer occupied layer launches one line, including after clearing the roof or base");
    check(takeoff, "the first movement stays vertical after the pilot moves during the warning");
    check(smooth, "polar routes match gate velocities, visit the pilot and return to the original slot");
}

template <typename Check> void runEnemyFlightChecks(Check check) {
    using namespace galaga;
    checkFormationShapes(check);
    checkPolarAttacks(check);
    Game3D game;
    game.startRun(1);     // Cuadrado del primer sector Normal.
    game.respawn = 90.0f; // Se observa una escuadra entera sin bajas por contacto.
    std::reverse(game.enemies.begin(), game.enemies.end());
    const int side = game.formationSide;
    const auto flying = [](const Enemy& e) {
        return e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Returning;
    };
    const auto distance = [](flight::Point3 a, flight::Point3 b) {
        return std::hypot(std::hypot(a.x - b.x, a.y - b.y), a.z - b.z);
    };
    // Primera salida de la semilla 1, con el piloto quieto. Medimos la
    // trayectoria en 3D, con independencia de la cámara y del giro del modelo.
    const auto route =
        flight::makeBlockRoute({game.player.x, game.player.y, game.playerZ}, 0, false, false, 0.0f);
    const auto at = [&](float seconds) { return flight::columnPosition(route, seconds); };
    bool timed = route.knotTime(2) == flight::OutboundSeconds &&
                 route.knotTime(5) == flight::OutboundSeconds + flight::InboundSeconds;
    for (int knot = 0; knot <= AttackRoute::Legs; ++knot) {
        timed &= distance(at(route.knotTime(knot)), route.points[knot + 1]) < 0.0001f;
    }
    for (std::size_t i = 1; i < route.time.size(); ++i) {
        timed &= route.time[i] > route.time[i - 1] && std::isfinite(route.rate[i]) && route.rate[i] > 0;
    }
    check(timed, "the route visits every waypoint in order and keeps the target and docking times");

    const auto direction = [&](int millisecond) {
        const auto start = flight::coordinates(at(millisecond / 1000.0f));
        const auto end = flight::coordinates(at((millisecond + 1) / 1000.0f));
        return glm::normalize(end - start);
    };
    float peakDegrees = 0.0f;
    for (int i = 0; i <= 4500; ++i) {
        // Comparamos el primer y el último milisegundo de cada ventana de 100 ms.
        const float cosine = glm::dot(direction(i), direction(i + 99));
        const float angle = glm::degrees(std::acos(std::clamp(cosine, -1.0f, 1.0f)));
        if (!std::isfinite(angle)) {
            peakDegrees = 180.0f;
            break;
        }
        peakDegrees = std::max(peakDegrees, angle);
    }
    check(peakDegrees < 45.0f, "the opening line turns less than 45 degrees in every 100 ms window");

    // Las dos curvas deben dar la misma velocidad en la puerta, aunque cada
    // tramo interior tenga su propio tiempo y cada nave salga de otro puesto.
    bool matched = true;
    for (int gate : {1, 6}) {
        int knot = gate - 1;
        float rate = route.rate[knot * route.stepsPerLeg];
        const auto velocity = route.tangent[knot] * rate;
        matched &= glm::distance(velocity, flight::gateVelocity(route, gate)) < 0.0001f;
        const float sign = gate == 1 ? -1.0f : 1.0f;
        const auto handle = flight::coordinates(flight::dockingHandle(route, gate, sign, 4.0f));
        const auto bezierVelocity =
            sign * 4.0f * (handle - flight::coordinates(route.points[gate])) / flight::JoinSeconds;
        matched &= glm::distance(velocity, bezierVelocity) < 0.0001f;
    }
    check(matched, "orbital Bezier and the timed spline agree in velocity at both gates");

    bool layeredLines = true, clearLayers = true, clearFollowers = true;
    struct Viewpoint {
        float yaw, elevation;
        Vec2 offset;
    };
    const Viewpoint viewpoints[]{{3.4f, -BossOrbit::MaxElevation, {}},
                                 {3.4f, 0.0f, {}},
                                 {3.4f, BossOrbit::MaxElevation, {}},
                                 {0.78f, 1.06f, {}},
                                 {-0.78f, -1.06f, {}},
                                 {0.0f, -0.45f, {}},
                                 {0.7f, -0.45f, {9.0f, -9.0f}}};
    for (unsigned seed : {2u, 8u}) {
        for (Difficulty mode : {Difficulty::Normal, Difficulty::Hard}) {
            for (const auto& viewpoint : viewpoints) {
                Game3D volume;
                volume.selectDifficulty(mode);
                volume.startRun(seed);
                volume.orbit = BossOrbit{viewpoint.yaw, viewpoint.elevation, Game3D::FormationMinRadius};
                volume.formationOffset = viewpoint.offset;
                volume.update({});
                volume.respawn = 60.0f;
                std::array<bool, flight::VolumeLayers> launched{};
                int finishedLines = 0;
                bool wasActive = false;
                for (int tick = 0; tick < 60 * 50 && finishedLines < flight::VolumeLayers; ++tick) {
                    volume.update({});
                    int activeLayer = -1;
                    for (const auto& e : volume.enemies) {
                        if (e.phase != EnemyPhase::Warning && !flying(e)) {
                            continue;
                        }
                        if (activeLayer < 0) {
                            activeLayer = e.layer;
                        }
                        layeredLines &= e.layer == activeLayer;
                        if (!flying(e)) {
                            continue;
                        }
                        launched.at(e.layer) = true;
                        for (const auto& other : volume.enemies) {
                            if (other.id == e.id) {
                                continue;
                            }
                            const bool separated =
                                distance({e.pos.x, e.pos.y, e.z}, {other.pos.x, other.pos.y, other.z}) >=
                                e.radius + other.radius;
                            if (other.phase == EnemyPhase::Formation || other.phase == EnemyPhase::Warning) {
                                clearLayers &= separated;
                            }
                            if (flying(other)) {
                                clearFollowers &= separated;
                            }
                        }
                    }
                    if (wasActive && activeLayer < 0) {
                        ++finishedLines;
                    }
                    wasActive = activeLayer >= 0;
                }
                layeredLines &= finishedLines == flight::VolumeLayers &&
                                std::all_of(launched.begin(), launched.end(), [](bool seen) { return seen; });
            }
        }
    }
    check(layeredLines, "each volume launches one row at a time and rotates through all three layers");
    check(clearLayers, "volumetric attack lines clear the parked hulls when leaving and returning at the "
                       "equator and both poles");
    check(clearFollowers, "volumetric followers keep their clearance even on close turns and near the poles");
    // Unir las posiciones evita saltos. Comparamos también las velocidades
    // a ambos lados de los empalmes para detectar un frenazo o un giro brusco.
    bool smooth = true, separated = true;
    const auto inspectRoute = [&](float flank, flight::Point3 target, bool depthColumn) {
        const auto path = flight::makeAttackRoute(flank, target, depthColumn);
        const flight::Point3 slot{2.0f, 16.0f, 1.5f};
        const auto point = [&](float t) {
            if (t < flight::DiveSeconds) {
                return flight::divePosition(path, slot, t);
            }
            return flight::returnPosition(path, slot, t - flight::DiveSeconds);
        };
        for (int knot = 0; knot <= 5; ++knot) {
            const float t = flight::JoinSeconds + path.knotTime(knot);
            constexpr float h = 0.002f;
            const auto before = point(t - h), at = point(t), after = point(t + h);
            const flight::Point3 incoming{(at.x - before.x) / h, (at.y - before.y) / h,
                                          (at.z - before.z) / h};
            const flight::Point3 outgoing{(after.x - at.x) / h, (after.y - at.y) / h, (after.z - at.z) / h};
            smooth &= distance(incoming, outgoing) < 0.23f;
        }
        for (float t = flight::LaunchStagger; t <= path.time.back(); t += Game3D::Step) {
            separated &= distance(flight::columnPosition(path, t),
                                  flight::columnPosition(path, t - flight::LaunchStagger)) >
                         2 * Game3D::EnemyHitRadius;
        }
    };
    for (float flank : {-1.0f, 1.0f}) {
        for (float x : {-Game3D::PlayerLimitX, 0.0f, Game3D::PlayerLimitX}) {
            for (float z : {Game3D::PlayerMinZ, 0.7f, Game3D::PlayerMaxZ}) {
                inspectRoute(flank, {x, -4.0f, z}, false);
                inspectRoute(flank, {x, -4.0f, z}, true);
            }
        }
    }
    check(smooth, "velocity is continuous at the merge, dive, turn and split on both mirrored routes");
    check(separated,
          "successive hulls keep their clearance on the shared route at the corners of the playfield");
    // La cara de partida depende del piloto, aunque los puestos sigan fijos.
    // Medimos también la separación con las naves que permanecen en el bloque.
    for (int quarter = 0; quarter < 4; ++quarter) {
        Game3D approach;
        approach.startRun(1);
        Input rotate;
        rotate.orbitYaw = quarter * 1.5707963f;
        rotate.orbitPitch = -approach.orbit.elevation;
        approach.update(rotate);
        approach.respawn = 60.0f;
        bool edge = true, clear = true, reunited = false;
        int warned = 0;
        bool inFlight = false;
        for (int tick = 0; tick < 60 * 22 && !reunited; ++tick) {
            approach.update({});
            int active = 0;
            for (const auto& e : approach.enemies) {
                if (e.phase == EnemyPhase::Warning) {
                    const bool rows = quarter % 2 == 0;
                    const int expected = quarter == 1 || quarter == 2 ? side - 1 : 0;
                    edge &= (rows ? e.row : e.column) == expected;
                    ++active;
                }
                if (!flying(e)) {
                    continue;
                }
                inFlight = true;
                for (const auto& other : approach.enemies) {
                    if (other.phase != EnemyPhase::Formation) {
                        continue;
                    }
                    clear &= distance({e.pos.x, e.pos.y, e.z}, {other.pos.x, other.pos.y, other.z}) >=
                             e.radius + other.radius;
                }
            }
            warned = std::max(warned, active);
            reunited =
                inFlight && std::all_of(approach.enemies.begin(), approach.enemies.end(),
                                        [](const Enemy& e) { return e.phase == EnemyPhase::Formation; });
        }
        check(warned == side && edge && reunited,
              "the closest face launches as a complete line and docks from the same fixed block");
        check(clear, "the departing and returning line clears the hulls still in their cells");
    }
    for (int group = 0; group < 3; ++group) {
        std::vector<int> departure(side);
        std::vector<flight::Point3> leaderTrail;
        int sharedDiveSamples = 0, sharedReturnSamples = 0;
        bool selected = false, together = true, docked = false;
        for (int tick = 0; tick < 60 * 22 && !docked; ++tick) {
            game.update({});
            const int warned =
                static_cast<int>(std::count_if(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                    return e.phase == EnemyPhase::Warning;
                }));
            if (warned == side && !selected) {
                bool edge = true;
                for (const auto& enemy : game.enemies) {
                    if (enemy.phase != EnemyPhase::Warning) {
                        continue;
                    }
                    edge &= group == 0 ? enemy.row == 0 : enemy.column == (group == 1 ? side - 1 : 0);
                }
                check(edge, "one complete physical edge launches, starting with the lower row then both "
                            "depth flanks");
                selected = true;
            }

            const auto leader = std::find_if(game.enemies.begin(), game.enemies.end(),
                                             [&](const Enemy& e) { return flying(e) && e.launchOrder == 0; });
            // Guardamos lo que ha hecho el líder en pantalla. En el pasillo
            // compartido cada seguidor debe pasar por esos mismos puntos XYZ.
            leaderTrail.push_back(leader == game.enemies.end()
                                      ? flight::Point3{}
                                      : flight::Point3{leader->pos.x, leader->pos.y, leader->z});
            for (const Enemy& enemy : game.enemies) {
                if (!flying(enemy)) {
                    continue;
                }
                const int order = enemy.launchOrder;
                if (order < 0 || order >= side) {
                    together = false;
                    continue;
                }
                if (!departure[order]) {
                    departure[order] = tick;
                }
                const bool commonDive =
                    enemy.phase == EnemyPhase::Diving && enemy.timer > flight::JoinSeconds + 0.15f;
                const bool commonReturn = enemy.phase == EnemyPhase::Returning && enemy.timer < 2.4f;
                if (order == 0 || !(commonDive || commonReturn)) {
                    continue;
                }
                const int earlier = tick - (departure[order] - departure[0]);
                together &= distance({enemy.pos.x, enemy.pos.y, enemy.z}, leaderTrail.at(earlier)) < 0.32f;
                if (commonDive) {
                    ++sharedDiveSamples;
                }
                if (commonReturn) {
                    ++sharedReturnSamples;
                }
            }
            docked = departure.back() &&
                     std::all_of(game.enemies.begin(), game.enemies.end(),
                                 [](const Enemy& e) { return e.phase == EnemyPhase::Formation; });
        }
        bool staggered = departure[0] > 0;
        for (int i = 1; i < side; ++i) {
            staggered &= std::abs((departure[i] - departure[i - 1]) * Game3D::Step -
                                  flight::OrbitalLaunchStagger) <= 1.1f * Game3D::Step;
        }
        check(selected && staggered && docked,
              "the ships depart one by one and all recover their assigned slots");
        check(together && sharedDiveSamples > 120 && sharedReturnSamples > 180,
              "followers trace the leader's recorded positions during both the dive and the return");
    }

    Game3D damaged;
    damaged.startRun(1);
    damaged.respawn = 60.0f;
    damaged.enemies[1].alive = false;
    while (damaged.stageTime < 9.0f && std::none_of(damaged.enemies.begin(), damaged.enemies.end(), flying)) {
        damaged.update({});
    }
    const auto leader = std::find_if(damaged.enemies.begin(), damaged.enemies.end(), [&](const Enemy& e) {
        return e.alive && flying(e) && e.launchOrder == 0;
    });
    check(leader != damaged.enemies.end(),
          "a gap in the lower row still allows the rest of the line to launch");
    const int leaderId = leader->id;
    Game3D intact = damaged;
    leader->alive = false;
    bool sameFlight = true, backInSlot = false;
    for (int tick = 0; tick < 60 * 12 && !backInSlot; ++tick) {
        damaged.update({});
        intact.update({});
        int docked = 0;
        for (std::size_t i = 0; i < damaged.enemies.size(); ++i) {
            const auto& wing = damaged.enemies[i];
            if (wing.id == leaderId || !wing.alive) {
                continue;
            }
            const auto& original = intact.enemies[i];
            sameFlight &= wing.phase == original.phase && wing.pos.x == original.pos.x &&
                          wing.pos.y == original.pos.y && wing.z == original.z;
            if (wing.row > 0) {
                sameFlight &= wing.phase == EnemyPhase::Formation;
            }
            if (wing.row == 0 && wing.phase == EnemyPhase::Formation) {
                ++docked;
            }
        }
        backInSlot = docked == side - 2;
    }
    check(sameFlight && backInSlot, "loss of the leader leaves the other ships' timetable and path intact");
}
