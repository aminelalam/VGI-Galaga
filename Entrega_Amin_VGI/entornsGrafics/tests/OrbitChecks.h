#pragma once

void checkBlockOrbit() {
    bool canAim = true, outsideFirst = true, insideNext = true, bounds = true;
    for (float yaw : {0.0f, 1.5707963f, 3.1415926f, -1.5707963f}) {
        Game3D game;
        game.startRun(1);
        // Colocamos la formación en sus puestos antes del primer aviso.
        for (auto& e : game.enemies) {
            e.timer = 0;
            e.phase = EnemyPhase::Formation;
            e.pos = e.previous = e.slot;
            e.z = e.previousZ = e.slotZ;
        }
        Input look;
        look.orbitYaw = yaw;
        look.orbitPitch = -game.orbit.elevation;
        game.update(look);
        const auto axes = game.shipAxes();
        auto inSight = [&](const Enemy& e) {
            return axes.toLocal(e.pos.x - game.player.x, e.pos.y - game.player.y, e.z - game.playerZ);
        };
        const auto& interior = game.enemies[game.formationSide + 1];
        const auto offset = inSight(interior);
        std::vector<int> ray;
        for (int i = 0; i < static_cast<int>(game.enemies.size()); ++i) {
            const auto e = inSight(game.enemies[i]);
            if (std::abs(e.x - offset.x) < 0.01f && std::abs(e.z - offset.z) < 0.01f) {
                ray.push_back(i);
            }
        }
        check(ray.size() == static_cast<std::size_t>(game.formationSide),
              "a sightline through the square crosses every depth cell");
        std::sort(ray.begin(), ray.end(),
                  [&](int a, int b) { return inSight(game.enemies[a]).y < inSight(game.enemies[b]).y; });
        for (int tick = 0; tick < 90; ++tick) {
            auto gap = inSight(interior);
            if (std::hypot(gap.x, gap.z) < 0.10f &&
                std::hypot(game.flightVelocity.x, game.flightVelocity.z) < 0.05f) {
                break;
            }
            const auto stoppingDistance = [](float speed) {
                return speed * std::abs(speed) / (2.0f * 36.0f);
            };
            const float lateral = galaga::verification::lateralControl(game, gap.x);
            gap.z -= stoppingDistance(game.flightVelocity.z);
            Input strafe;
            strafe.left = lateral < 0;
            strafe.right = lateral > 0;
            strafe.up = gap.z > 0.06f;
            strafe.down = gap.z < -0.06f;
            game.update(strafe);
        }
        const auto aligned = inSight(interior);
        canAim &=
            std::hypot(aligned.x, aligned.z) < 0.12f && game.aimTarget(0.0f) == &game.enemies[ray.front()];
        // Disparos sueltos permiten atribuir el impacto al casco que estaba
        // delante en ese instante, aunque la parte blindada requiera dos tiros.
        for (int shot = 0; shot < 3 && game.enemies[ray[0]].alive; ++shot) {
            game.update({false, false, true});
            ticks(game, 50);
            outsideFirst &= game.enemies[ray[1]].hp == game.enemies[ray[1]].maxHp;
        }
        outsideFirst &= !game.enemies[ray[0]].alive && game.aimTarget(0.0f) == &game.enemies[ray[1]];
        game.update({false, false, true});
        ticks(game, 55);
        insideNext &= game.enemies[ray[1]].hp < game.enemies[ray[1]].maxHp &&
                      game.remaining() >= static_cast<int>(game.enemies.size()) - 2;
        game.pause();
        const auto before = game.formationOffset;
        const float beforeYaw = game.orbit.azimuth;
        Input move;
        move.right = true;
        move.orbitYaw = 0.7f;
        move.approach = true;
        game.update(move);
        bounds &= game.formationOffset.x == before.x && game.orbit.azimuth == beforeYaw;
    }
    check(canAim && outsideFirst && insideNext,
          "manual aim hits the outside hull then the exposed interior from front, both flanks and rear");
    check(bounds, "pause freezes both the orbit angle and the independent formation sight offset");
    Game3D radial;
    radial.startRun(1);
    Input movement;
    movement.retreat = true;
    movement.right = true;
    ticks(radial, 180, movement);
    const auto origin = Game3D::FormationCenter;
    auto fromCenter = [&] {
        return radial.shipAxes().toLocal(radial.player.x - origin.x, radial.player.y - origin.y,
                                         radial.playerZ - origin.z);
    };
    const auto outer = fromCenter();
    movement = {};
    movement.approach = true;
    movement.orbitYaw = 1.5707963f;
    radial.update(movement);
    movement.orbitYaw = 0.0f;
    ticks(radial, 180, movement);
    const auto inner = fromCenter();
    check(std::abs(outer.y + Game3D::FormationMaxRadius) < 0.001f &&
              std::abs(inner.y + Game3D::FormationMinRadius) < 0.001f &&
              std::abs(outer.x - Game3D::FormationStrafeLimit) < 0.001f &&
              std::abs(inner.x - outer.x) < 0.001f,
          "zoom limits and lateral aim remain independent when orbiting to another side of the block");
}

void checkBossOrbit() {
    Game3D orbitGame;
    orbitGame.startRun(42);
    orbitGame.level = 3;
    orbitGame.phase = Phase::Upgrade;
    orbitGame.skipUpgrade(); // Entrar en el sector 4 por la misma transición que el jugador.
    check(orbitGame.orbitalFight(), "sector four enables the orbital controller");

    for (float angle : {0.0f, 1.5707963f, 3.1415926f, -1.5707963f}) {
        Game3D game = orbitGame;
        Input drag;
        drag.orbitYaw = angle;
        drag.orbitPitch = 0.44f;
        drag.fire = true;
        game.update(drag);
        const auto& boss = game.enemies.front();
        const float dx = boss.pos.x - game.player.x, dy = boss.pos.y - game.player.y,
                    dz = boss.z - game.playerZ;
        check(std::abs(std::sqrt(dx * dx + dy * dy + dz * dz) - game.orbit.radius) < 0.001f,
              "azimuth and elevation preserve the distance to the center of the boss");
        const auto bullet = game.bullets.front();
        const float towardBoss =
            (dx * bullet.velocityX + dy * bullet.forwardSpeed() + dz * bullet.velocityZ) / game.orbit.radius;
        check(std::abs(towardBoss - Game3D::PlayerShotSpeed) < 0.001f,
              "the bow fires along the orbital sightline");
        ticks(game, 50);
        check(game.bossHealth < game.bossMaxHealth, "shots reach the boss from every quadrant");
        // Aislamos la salva dirigida para que un golpe de la onda global no
        // pueda dar esta prueba por buena. La siguiente onda sigue en espera.
        game.bossWave.phase = BossWavePhase::Rest;
        game.bossWave.age = 0;
        game.bossWave.radius = BossWave::EndRadius;
        const float before = game.health;
        ticks(game, 165);
        check(game.health < before, "the aimed boss volley hits a stationary pilot in every quadrant");
    }

    Input closer, farther;
    closer.approach = true;
    farther.retreat = true;
    ticks(orbitGame, 120, closer);
    check(orbitGame.orbit.radius == BossOrbit::MinRadius, "approach stops before hull contact");
    ticks(orbitGame, 180, farther);
    check(orbitGame.orbit.radius == BossOrbit::MaxRadius, "retreat stops at the outer orbit");
    orbitGame.pause();
    const float yaw = orbitGame.orbit.azimuth;
    closer.orbitYaw = 0.5f;
    orbitGame.update(closer);
    check(orbitGame.orbit.azimuth == yaw && orbitGame.orbit.radius == BossOrbit::MaxRadius,
          "pause freezes the orbit");
}

void checkFlightDynamics() {
    constexpr float pi = 3.14159265f;
    auto dot = [](FlightVector a, FlightVector b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    bool continuous = true, inverted = true, closed = true, physicalLatitude = true;
    for (bool boss : {false, true}) {
        for (float sign : {-1.0f, 1.0f}) {
            Game3D game;
            game.startRun(12);
            if (boss) {
                game.level = 3;
                game.phase = Phase::Upgrade;
                game.skipUpgrade();
            }
            Input drag;
            drag.orbitPitch = -game.orbit.elevation;
            game.update(drag);
            const auto initial = game.orbit.axes();
            drag.orbitPitch = sign * pi / 90.0f;
            for (int i = 1; i <= 180; ++i) {
                const auto before = game.orbit.axes();
                game.update(drag);
                const auto after = game.orbit.axes();
                continuous &= dot(before.up, after.up) > 0.999f && dot(before.right, after.right) > 0.999f;
                if (i == 90) {
                    inverted &= after.up.z < -0.999f && std::abs(game.orbit.elevation) < 0.001f;
                }
                const float relativeZ =
                    game.playerZ - (boss ? game.enemies.front().z : Game3D::FormationCenter.z);
                physicalLatitude &=
                    std::abs(std::sin(game.orbit.elevation) - relativeZ / game.orbit.radius) < 0.0001f;
                if (i == 45) {
                    auto atPole = game.orbit;
                    atPole.turn(0.1f, 0.0f);
                    const auto local = before.toLocal(-atPole.axes().forward.x, -atPole.axes().forward.y,
                                                      -atPole.axes().forward.z);
                    continuous &= local.x > 0.09f && dot(atPole.axes().up, after.up) > 0.999f;
                }
            }
            closed &= dot(initial.forward, game.orbit.axes().forward) > 0.99999f &&
                      dot(initial.up, game.orbit.axes().up) > 0.99999f;
        }
    }
    check(
        continuous && inverted && closed,
        "both orbital arenas traverse both poles and return from inverted flight with continuous pilot axes");
    check(physicalLatitude, "boss pulse latitude matches the ship's physical height throughout a full orbit");

    bool coasts = true, brakes = true, stable = true, preciseStop = true;
    for (int rate : {30, 60, 120}) {
        Game3D game;
        game.startRun(12);
        Input right;
        right.right = true;
        for (int i = 0; i < rate / 2; ++i) {
            game.update(right, 1.0f / rate);
        }
        const float start = game.formationOffset.x;
        auto reversed = game;
        Input left;
        left.left = true;
        game.update({}, 1.0f / rate);
        reversed.update(left, 1.0f / rate);
        coasts &=
            game.formationOffset.x > start && game.flightVelocity.x == 6.0f && game.lateralThrust == 0.0f;
        brakes &= reversed.flightVelocity.x > 0 && reversed.flightVelocity.x < game.flightVelocity.x;
        auto stopped = reversed;
        while (stopped.flightVelocity.x > 0.0f) {
            stopped.update(left, 1.0f / rate);
        }
        const float stopPosition = stopped.formationOffset.x;
        auto diagonalBrake = game;
        Input upLeft = left;
        upLeft.up = true;
        const float startDiagonal = diagonalBrake.formationOffset.x;
        for (int i = 0; i < rate / 5; ++i) {
            diagonalBrake.update(upLeft, 1.0f / rate);
        }
        preciseStop &= std::abs(stopPosition - start - 0.375f) < 0.001f &&
                       std::abs(diagonalBrake.formationOffset.x - startDiagonal - 0.375f) < 0.001f &&
                       diagonalBrake.flightVelocity.x == 0.0f;
        stopped.update({}, 1.0f / rate);
        brakes &= stopped.flightVelocity.x == 0.0f && stopped.formationOffset.x == stopPosition;
        for (int i = 1; i < rate / 2; ++i) {
            game.update({}, 1.0f / rate);
            reversed.update(left, 1.0f / rate);
        }
        stable &= std::abs(game.formationOffset.x - 5.25f) < 0.001f && game.flightVelocity.x == 6.0f &&
                  reversed.flightVelocity.x < -5.5f && reversed.formationOffset.x < start;
    }
    check(coasts && brakes && stable,
          "thrust, coasting and counter-thrust preserve momentum and stopping distance at 30, 60 and 120 Hz");
    check(preciseStop, "braking from six units per second stops after 0.375 units even during a climb");

    bool ramp = true, stop = true, reverse = true, diagonal = true, frozen = true;
    for (bool boss : {false, true}) {
        for (int rate : {30, 60, 120}) {
            Game3D game;
            game.startRun(12);
            if (boss) {
                game.level = 3;
                game.phase = Phase::Upgrade;
                game.skipUpgrade();
            }
            const float dt = 1.0f / rate;
            const auto initial = game.orbit;
            Input turn;
            turn.orbitSteer.y = 1.0f;
            game.update(turn, dt);
            ramp &= std::abs(game.orbitVelocity.y - 4.0f * Game3D::OrbitTurnSpeed * dt) < 1e-5f;
            for (int i = 1; i < rate / 2; ++i) {
                game.update(turn, dt);
            }
            ramp &= std::abs(game.orbitVelocity.y - Game3D::OrbitTurnSpeed) < 1e-5f;
            // Al soltar, la nave completa medio segundo más a velocidad constante.
            for (int i = 0; i < rate / 2; ++i) {
                game.update({}, dt);
            }
            auto expected = initial;
            expected.turn(0, Game3D::OrbitTurnSpeed * (1.0f - 0.25f / 2.0f));
            ramp &= std::abs(game.orbitVelocity.y - Game3D::OrbitTurnSpeed) < 1e-5f &&
                    dot(expected.axes().forward, game.shipAxes().forward) > 0.999999f;

            // La tecla opuesta frena primero y deja tiempo para soltar en reposo.
            turn.orbitSteer.y = -1.0f;
            game.update(turn, dt);
            reverse &= game.orbitVelocity.y > 0 && game.orbitVelocity.y < Game3D::OrbitTurnSpeed;
            for (int i = 1; i < rate / 5; ++i) {
                game.update(turn, dt);
            }
            expected.turn(0, Game3D::OrbitTurnSpeed * Game3D::LateralBrakeTime / 2.0f);
            stop &= game.orbitVelocity.y == 0 &&
                    dot(expected.axes().forward, game.shipAxes().forward) > 0.999999f;
            auto reversing = game;
            for (int i = 0; i < rate / 2; ++i) {
                game.update({}, dt);
                reversing.update(turn, dt);
            }
            stop &= game.orbitVelocity.y == 0 &&
                    dot(expected.axes().forward, game.shipAxes().forward) > 0.999999f;
            reverse &= reversing.orbitVelocity.y < -0.99f * Game3D::OrbitTurnSpeed;
            turn.orbitSteer = {1.0f, -1.0f};
            for (int i = 0; i < rate / 2; ++i) {
                game.update(turn, dt);
            }
            diagonal &= std::abs(std::hypot(game.orbitVelocity.x, game.orbitVelocity.y) -
                                 Game3D::OrbitTurnSpeed) < 1e-5f;
            const auto coast = game.orbitVelocity;
            game.update({}, dt);
            diagonal &= std::abs(coast.x - game.orbitVelocity.x) < 1e-5f &&
                        std::abs(coast.y - game.orbitVelocity.y) < 1e-5f;
            turn.orbitSteer = {-1.0f, 0.0f};
            for (int i = 0; i < rate / 5; ++i) {
                game.update(turn, dt);
            }
            diagonal &= game.orbitVelocity.x == 0 && std::abs(coast.y - game.orbitVelocity.y) < 1e-5f;
            turn.orbitSteer = {1.0f, 0.0f};
            for (int i = 0; i < rate / 2; ++i) {
                game.update(turn, dt);
                diagonal &= std::hypot(game.orbitVelocity.x, game.orbitVelocity.y) <=
                            Game3D::OrbitTurnSpeed + 1e-5f;
            }
            const auto before = game.shipAxes();
            game.pause();
            game.update({}, dt);
            frozen &= dot(before.forward, game.shipAxes().forward) > 0.999999f;
            game.phase = Phase::Upgrade;
            game.skipUpgrade();
            frozen &= game.orbitVelocity.x == 0 && game.orbitVelocity.y == 0;
        }
    }
    check(ramp && stop,
          "orbital pitch coasts until counter-steer and stops at the same angle at 30, 60 and 120 Hz");
    check(reverse && diagonal,
          "counter-steering brakes before reversing and diagonal steering preserves the target speed");
    check(frozen, "pausing freezes an orbital turn and entering another sector clears angular velocity");
}
