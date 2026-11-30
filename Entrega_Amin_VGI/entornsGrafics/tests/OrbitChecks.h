#pragma once

void checkBlockOrbit() {
    bool canAim = true, outsideFirst = true, insideNext = true, bounds = true;
    for (float yaw : {0.f, 1.5707963f, 3.1415926f, -1.5707963f}) {
        Game3D game;
        game.startRun(1);
        // Para comparar las cuatro caras situamos las dieciséis naves en sus
        // puestos antes del primer aviso. El piloto usa los controles normales.
        for (auto& e : game.enemies) {
            e.timer = 0;
            e.phase = EnemyPhase::Formation;
            e.pos = e.previous = e.slot;
            e.z = e.previousZ = e.slotZ;
        }
        Input look;
        look.orbitDragX = yaw;
        look.orbitDragY = -game.orbit.elevation;
        game.update(look);
        const auto axes = game.shipAxes();
        auto inSight = [&](const Enemy& e) {
            return axes.toLocal(e.pos.x-game.player.x,e.pos.y-game.player.y,e.z-game.playerZ);
        };
        const auto offset = inSight(game.enemies[5]); // Una celda interior.
        std::vector<int> ray;
        for (int i=0; i<16; ++i) {
            const auto e = inSight(game.enemies[i]);
            if (std::abs(e.x-offset.x)<.01f && std::abs(e.z-offset.z)<.01f) ray.push_back(i);
        }
        check(ray.size()==4, "a sightline through the square crosses four separate depth cells");
        std::sort(ray.begin(),ray.end(),[&](int a,int b){
            return inSight(game.enemies[a]).y < inSight(game.enemies[b]).y;
        });
        for (int tick=0; tick<60; ++tick) {
            const auto gap = inSight(game.enemies[5]);
            if (std::hypot(gap.x,gap.z)<.10f) break;
            Input strafe;
            strafe.left = gap.x<-.06f; strafe.right = gap.x>.06f;
            strafe.up = gap.z>.06f; strafe.down = gap.z<-.06f;
            game.update(strafe);
        }
        const auto aligned = inSight(game.enemies[5]);
        canAim &= std::hypot(aligned.x,aligned.z)<.12f && game.aimTarget(0.f)==&game.enemies[ray.front()];
        // Disparos sueltos permiten atribuir el impacto al casco que estaba
        // delante en ese instante, aunque la parte blindada requiera dos tiros.
        for (int shot=0; shot<3 && game.enemies[ray[0]].alive; ++shot) {
            game.update({false,false,true});
            ticks(game,50);
            outsideFirst &= game.enemies[ray[1]].hp==game.enemies[ray[1]].maxHp;
        }
        outsideFirst &= !game.enemies[ray[0]].alive && game.aimTarget(0.f)==&game.enemies[ray[1]];
        game.update({false,false,true});
        ticks(game,55);
        insideNext &= game.enemies[ray[1]].hp<game.enemies[ray[1]].maxHp && game.remaining()>=14;
        game.pause();
        const auto before = game.formationOffset;
        const float beforeYaw = game.orbit.azimuth;
        Input move;
        move.right = true; move.orbitDragX = .7f; move.approach = true;
        game.update(move);
        bounds &= game.formationOffset.x==before.x && game.orbit.azimuth==beforeYaw;
    }
    check(canAim && outsideFirst && insideNext,
          "manual aim hits the outside hull then the exposed interior from front, both flanks and rear");
    check(bounds,"pause freezes both the orbit angle and the independent formation sight offset");
    Game3D radial;
    radial.startRun(1);
    Input movement;
    movement.retreat=true;
    movement.right=true;
    ticks(radial,180,movement);
    const auto origin=Game3D::FormationCenter;
    auto fromCenter=[&]{
        return radial.shipAxes().toLocal(radial.player.x-origin.x,radial.player.y-origin.y,radial.playerZ-origin.z);
    };
    const auto outer=fromCenter();
    movement={};
    movement.approach=true;
    movement.orbitDragX=1.5707963f;
    radial.update(movement);
    movement.orbitDragX=0.f;
    ticks(radial,180,movement);
    const auto inner=fromCenter();
    check(std::abs(outer.y+Game3D::FormationMaxRadius)<.001f && std::abs(inner.y+Game3D::FormationMinRadius)<.001f &&
          std::abs(outer.x-Game3D::FormationStrafeLimit)<.001f && std::abs(inner.x-outer.x)<.001f,
          "zoom limits and lateral aim remain independent when orbiting to another side of the block");
}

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
