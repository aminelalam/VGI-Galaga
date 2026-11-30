#pragma once
#include "Game3D.h"
#include <algorithm>
#include <cmath>

namespace galaga::enemyAim {

inline void turnHull(Enemy& enemy, float dt) {
    FlightVector direction{0, -1, 0};
    if (enemy.phase != EnemyPhase::Formation && enemy.phase != EnemyPhase::Warning) {
        const float speed = std::hypot(enemy.velocityX, enemy.velocityY, enemy.velocityZ);
        if (speed < .05f) return;
        direction = {enemy.velocityX / speed, enemy.velocityY / speed, enemy.velocityZ / speed};
    }

    // En un cambio de tramo el casco necesita tiempo para seguir la tangente.
    // La guiñada gira en XY y el cabeceo mide la elevación sobre ese plano.
    const float yaw = std::atan2(enemy.forward.x, -enemy.forward.y);
    const float pitch = std::asin(std::clamp(enemy.forward.z, -1.f, 1.f));
    const float horizontal = std::hypot(direction.x, direction.y);
    const float targetYaw = horizontal > .001f ? std::atan2(direction.x, -direction.y) : yaw;
    const float targetPitch = std::atan2(direction.z, horizontal);
    constexpr float turnSpeed = 4.f; // Radianes por segundo para cada eje.
    const float limit = turnSpeed * dt;
    const float newYaw = yaw + std::clamp(std::remainder(targetYaw - yaw, 6.2831853f), -limit, limit);
    const float newPitch = pitch + std::clamp(targetPitch - pitch, -limit, limit);
    enemy.forward = {std::sin(newYaw) * std::cos(newPitch), -std::cos(newYaw) * std::cos(newPitch), std::sin(newPitch)};
}

inline FlightVector muzzle(const Enemy& enemy) {
    // Distancia al extremo delantero de los OBJ de abeja y escarabajo sobre su eje local −Y.
    const float length = (enemy.type == 0 ? .54f : .58f) * Game3D::EnemyScale;
    return {enemy.pos.x + length * enemy.forward.x, enemy.pos.y + length * enemy.forward.y,
            enemy.z + length * enemy.forward.z};
}

inline bool facesTarget(FlightVector forward, FlightVector toTarget) {
    const float distance = std::hypot(toTarget.x, toTarget.y, toTarget.z);
    // El producto escalar de vectores unitarios es el coseno del ángulo.
    constexpr float halfConeCos = .9238795f; // 22,5° a cada lado del morro.
    const float projection = forward.x * toTarget.x + forward.y * toTarget.y + forward.z * toTarget.z;
    return distance > .001f && projection >= halfConeCos * distance;
}
}
