#pragma once
#include "Game3D.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/quaternion.hpp>

namespace galaga::enemyAim {

inline void turnHull(Enemy& enemy, float dt, FlightVector direction) {
    const glm::vec3 target(direction.x, direction.y, direction.z);
    if (glm::length(target) < 0.05f) {
        return;
    }
    const glm::vec3 forward(enemy.forward.x, enemy.forward.y, enemy.forward.z);
    const glm::vec3 up(enemy.hullUp.x, enemy.hullUp.y, enemy.hullUp.z);
    const glm::vec3 desired = glm::normalize(target);
    glm::vec3 axis = glm::cross(forward, desired);
    const float sine = glm::length(axis);
    const float cosine = glm::clamp(glm::dot(forward, desired), -1.0f, 1.0f);
    if (sine < 1.0e-6f && cosine > 0.0f) {
        return;
    }

    // Giramos también el techo de la nave. Así puede pasar por el polo
    // e invertir las alas sin que el dibujo salte para recuperar una vertical.
    // Si el blanco está exactamente detrás, el techo actual define el viraje.
    if (sine > 1.0e-6f) {
        axis /= sine;
    } else {
        axis = up;
    }
    constexpr float turnRate = 4.0f; // Radianes por segundo.
    const float angle = std::min(std::atan2(sine, cosine), turnRate * dt);
    const auto rotation = glm::angleAxis(angle, axis);
    const auto nose = glm::normalize(rotation * forward);
    const auto right = glm::normalize(glm::cross(rotation * up, nose));
    const auto roof = glm::cross(nose, right);
    enemy.forward = {nose.x, nose.y, nose.z};
    enemy.hullUp = {roof.x, roof.y, roof.z};
}

inline FlightVector muzzle(const Enemy& enemy) {
    // Distancia al extremo delantero de los OBJ de abeja y escarabajo sobre su eje local −Y.
    float noseOffset = 0.58f;
    if (enemy.type == 0) {
        noseOffset = 0.54f;
    }
    const float length = noseOffset * Game3D::EnemyScale;
    return {enemy.pos.x + length * enemy.forward.x, enemy.pos.y + length * enemy.forward.y,
            enemy.z + length * enemy.forward.z};
}

inline bool facesTarget(FlightVector forward, FlightVector toTarget) {
    const float distance = std::hypot(toTarget.x, toTarget.y, toTarget.z);
    // El producto escalar de vectores unitarios es el coseno del ángulo.
    constexpr float halfConeCos = 0.9238795f; // 22,5° a cada lado del morro.
    const float projection = forward.x * toTarget.x + forward.y * toTarget.y + forward.z * toTarget.z;
    return distance > 0.001f && projection >= halfConeCos * distance;
}

inline bool clearShot(const Enemy& shooter, FlightVector target, const std::vector<Enemy>& enemies) {
    const auto start = muzzle(shooter);
    const FlightVector delta{target.x - start.x, target.y - start.y, target.z - start.z};
    const float lengthSquared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (lengthSquared < 0.0001f) {
        return false;
    }
    // El punto más cercano del segmento morro–jugador puede quedar antes
    // o después de la nave que nos cubre. Solo cuenta el tramo hasta el blanco.
    for (const Enemy& other : enemies) {
        if (!other.alive || other.timer < 0 || other.id == shooter.id) {
            continue;
        }
        const FlightVector offset{other.pos.x - start.x, other.pos.y - start.y, other.z - start.z};
        const float projection = offset.x * delta.x + offset.y * delta.y + offset.z * delta.z;
        const float along = std::clamp(projection / lengthSquared, 0.0f, 1.0f);
        const float dx = offset.x - along * delta.x, dy = offset.y - along * delta.y,
                    dz = offset.z - along * delta.z;
        const float clearance = other.radius + Game3D::EnemyShotRadius;
        if (dx * dx + dy * dy + dz * dz <= clearance * clearance) {
            return false;
        }
    }
    return true;
}
}
