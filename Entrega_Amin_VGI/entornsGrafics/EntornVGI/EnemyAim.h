#pragma once
#include "Game3D.h"
#include <algorithm>
#include <cmath>

namespace galaga::enemyAim {

inline void turnHull(Enemy& enemy, float dt, FlightVector direction) {
    // En un cambio de tramo el casco necesita tiempo para seguir la tangente.
    // La guiñada gira en XY y el cabeceo mide la elevación sobre ese plano.
    const float yaw = std::atan2(enemy.forward.x, -enemy.forward.y);
    const float pitch = std::asin(std::clamp(enemy.forward.z, -1.f, 1.f));
    const float horizontal = std::hypot(direction.x, direction.y);
    if (std::hypot(horizontal, direction.z) < .05f) return;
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

inline bool clearShot(const Enemy& shooter, FlightVector target, const std::vector<Enemy>& enemies) {
    const auto start = muzzle(shooter);
    const FlightVector delta{target.x-start.x, target.y-start.y, target.z-start.z};
    const float lengthSquared = delta.x*delta.x + delta.y*delta.y + delta.z*delta.z;
    if (lengthSquared < .0001f) return false;
    // El punto más cercano del segmento morro–jugador puede quedar antes
    // o después de la nave que nos cubre. Solo cuenta el tramo hasta el blanco.
    for (const Enemy& other : enemies) {
        if (!other.alive || other.timer < 0 || other.id == shooter.id) continue;
        const FlightVector offset{other.pos.x-start.x, other.pos.y-start.y, other.z-start.z};
        const float along = std::clamp((offset.x*delta.x + offset.y*delta.y + offset.z*delta.z)/lengthSquared, 0.f, 1.f);
        const float dx = offset.x-along*delta.x, dy = offset.y-along*delta.y, dz = offset.z-along*delta.z;
        const float clearance = other.radius + Game3D::EnemyShotRadius;
        if (dx*dx + dy*dy + dz*dz <= clearance*clearance) return false;
    }
    return true;
}
}
