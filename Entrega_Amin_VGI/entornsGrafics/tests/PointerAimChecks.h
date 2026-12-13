#pragma once

void checkPointerAim() {
    Game3D game = fixture();
    Enemy nearEnemy = game.enemies.front();
    nearEnemy.pos = nearEnemy.slot = nearEnemy.previous = {3.0f, 7.0f};
    Enemy farEnemy = nearEnemy;
    farEnemy.pos.y = farEnemy.slot.y = farEnemy.previous.y = 15.0f;
    game.enemies = {farEnemy, nearEnemy};
    game.pointerAim = {{3.0f, -12.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, true};
    FlightVector point{};
    check(game.pointerTarget(point) == &game.enemies[1] &&
              std::abs(point.y - (7.0f - nearEnemy.radius)) < 0.002f,
          "pointer ray selects the nearest enemy surface independent of vector order");
    game.update({false, false, true});
    const auto& bullet = game.bullets.front();
    check(bullet.previous.x == game.player.x && bullet.velocityX > 0.0f &&
              std::abs((point.x - bullet.previous.x) * bullet.velocityY -
                       (point.y - bullet.previous.y) * bullet.velocityX) < 0.002f,
          "pointer shot leaves the muzzle toward the selected off-axis surface");
    ticks(game, 30);
    check(game.hits == 1, "off-axis pointer shot hits through normal swept collision");

    game = fixture();
    game.stage = Stage::Boss;
    auto& boss = game.enemies.front();
    boss.type = 2;
    boss.radius = Game3D::BossHitRadius;
    game.pointerAim = {{0.0f, -12.0f, 2.0f}, {0.0f, 1.0f, 0.0f}, true};
    check(game.pointerTarget(point) == nullptr && std::abs(point.y - boss.pos.y) < 0.001f,
          "a ray above the boss hull uses the boss depth plane");
    game.pointerAim.origin = {2.5f, -12.0f, 0.0f};
    check(game.pointerTarget(point) == &boss && point.y < boss.pos.y,
          "boss wings intersect the pointer ray at their physical depth");

    game.startRun(7);
    ticks(game, 1);
    // El cursor apunta a espacio libre mientras giramos, nos desplazamos y
    // lanzamos el misil especial en un único paso.
    const Vec2 cursor{190.0f, 310.0f};
    game.pointerAim = camera3d::pointerRay(game, cursor);
    Input steer;
    steer.orbitYaw = 0.3f;
    steer.right = steer.special = true;
    game.update(steer);
    const auto newFrame = camera3d::scene(game);
    const auto& missile = game.bullets.front();
    game.pointerTarget(point);
    const auto sight = camera3d::projectToHud(newFrame, point);
    const glm::vec3 muzzle{missile.previous.x, missile.previous.y, missile.previousZ};
    const glm::vec3 target{point.x, point.y, point.z};
    const glm::vec3 velocity{missile.velocityX, missile.velocityY, missile.velocityZ};
    check(std::hypot(sight.x - cursor.x, sight.y - cursor.y) < 0.02f &&
              missile.kind == static_cast<int>(Weapon::Missile) &&
              glm::length(glm::normalize(target - muzzle) - glm::normalize(velocity)) < 0.001f,
          "Q missile uses the cursor and camera after orbit and strafe in the same tick");
}

void checkOffscreenContacts() {
    Game3D game = fixture();
    game.phase = Phase::Playing;
    camera3d::Frame camera;
    camera.projection = glm::perspective(glm::radians(55.0f), 16.0f / 9.0f, 0.1f, 250.0f);
    auto& e = game.enemies.front();
    e.pos = {0, 0};
    e.z = -10;
    check(!offscreenContacts(game, camera)[0].priority, "visible enemies have no edge warning");
    e.pos = {12, 0};
    e.phase = EnemyPhase::Diving;
    auto edge = offscreenContacts(game, camera)[0];
    check(edge.attacking && !edge.behind && edge.point.x > 1200,
          "a dive outside the right edge points right");
    e.pos = {-4, 0};
    e.z = 3;
    edge = offscreenContacts(game, camera)[0];
    check(edge.behind && edge.point.x < 50, "rear contacts preserve their left-right direction");
    e.pos = {0, 0};
    edge = offscreenContacts(game, camera)[0];
    check(edge.behind && edge.point.y > 600 && std::isfinite(edge.point.x),
          "directly behind has a finite rear cue");
    game.enemies.push_back(game.enemies.front());
    check(!offscreenContacts(game, camera)[1].priority, "nearby offscreen ships share a marker");
    game.enemies.front().alive = false;
    game.enemies.back().phase = EnemyPhase::Entering;
    check(!offscreenContacts(game, camera)[0].priority,
          "inactive and spawning ships do not raise a false warning");
}
