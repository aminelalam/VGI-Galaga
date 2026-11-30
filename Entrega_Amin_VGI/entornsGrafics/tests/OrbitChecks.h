#pragma once

void checkBossOrbit() {
    Game3D orbitGame;
    orbitGame.startRun(42);
    orbitGame.level = 3;
    orbitGame.phase = Phase::Upgrade;
    orbitGame.skipUpgrade(); // Entrar en el sector 4 por la misma transición que el jugador.
    check(orbitGame.orbitalFight(), "sector four enables the orbital controller");

    for (float angle : {0.f, 1.5707963f, 3.1415926f, -1.5707963f}) {
        Game3D game = orbitGame;
        Input drag;
        drag.orbitDragX = angle;
        drag.orbitDragY = .44f;
        drag.fire = true;
        game.update(drag);
        const auto& boss = game.enemies.front();
        const float dx = boss.pos.x-game.player.x, dy = boss.pos.y-game.player.y, dz = boss.z-game.playerZ;
        check(std::abs(std::sqrt(dx*dx+dy*dy+dz*dz)-game.orbit.radius)<.001f,
              "azimuth and elevation preserve the distance to the center of the boss");
        const auto bullet = game.bullets.front();
        const float towardBoss = (dx*bullet.velocityX + dy*bullet.forwardSpeed() + dz*bullet.velocityZ) / game.orbit.radius;
        check(std::abs(towardBoss-Game3D::PlayerShotSpeed)<.001f, "the bow fires along the orbital sightline");
        ticks(game,50);
        check(game.bossHealth<game.bossMaxHealth, "shots reach the boss from every quadrant");
        // Aislamos la salva dirigida para que un golpe de la onda global no
        // pueda dar esta prueba por buena. La siguiente onda sigue en espera.
        game.bossWave.phase = BossWavePhase::Rest;
        game.bossWave.age = 0;
        game.bossWave.radius = BossWave::EndRadius;
        const float before = game.health;
        ticks(game,165);
        check(game.health<before, "the aimed boss volley hits a stationary pilot in every quadrant");
    }

    Input closer, farther;
    closer.approach = true;
    farther.retreat = true;
    ticks(orbitGame,120,closer);
    check(orbitGame.orbit.radius==BossOrbit::MinRadius,"approach stops before hull contact");
    ticks(orbitGame,180,farther);
    check(orbitGame.orbit.radius==BossOrbit::MaxRadius,"retreat stops at the outer orbit");
    orbitGame.pause();
    const float yaw = orbitGame.orbit.azimuth;
    closer.orbitDragX = .5f;
    orbitGame.update(closer);
    check(orbitGame.orbit.azimuth==yaw && orbitGame.orbit.radius==BossOrbit::MaxRadius,"pause freezes the orbit");
}
