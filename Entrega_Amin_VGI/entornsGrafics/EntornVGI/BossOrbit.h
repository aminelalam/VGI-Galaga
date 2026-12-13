#pragma once
#include <algorithm>
#include <cmath>
#include <glm/gtc/quaternion.hpp>

namespace galaga {
struct FlightVector {
    float x, y, z;
};

struct FlightAxes {
    FlightVector right, forward, up;

    // En una base ortonormal, cada producto escalar es la coordenada
    // sobre ese eje: derecha del piloto, profundidad y altura local.
    FlightVector toLocal(float x, float y, float z) const {
        return {right.x * x + right.y * y + right.z * z, forward.x * x + forward.y * y + forward.z * z,
                up.x * x + up.y * y + up.z * z};
    }

    FlightVector toWorld(float x, float y, float z) const {
        return {right.x * x + forward.x * y + up.x * z, right.y * x + forward.y * y + up.y * z,
                right.z * x + forward.z * y + up.z * z};
    }
};

// El jefe es el centro de la esfera. Con ambos ángulos a cero miramos hacia
// +Y, la misma orientación que tiene la nave al entrar en una formación.
struct BossOrbit {
    float azimuth = 0, elevation = 0, radius = 16.0f;
    static constexpr float MinRadius = 7.0f, MaxRadius = 22.0f;
    static constexpr float MaxElevation = 1.57079633f; // Latitud geográfica del polo.

    BossOrbit(float longitude = 0, float latitude = 0, float distance = 16.0f)
        : azimuth(longitude), elevation(latitude), radius(distance),
          attitude(glm::angleAxis(longitude, glm::vec3{0, 0, 1}) *
                   glm::angleAxis(-latitude, glm::vec3{1, 0, 0})) {}

    FlightAxes axes() const {
        const glm::mat3 basis = glm::mat3_cast(attitude);
        return {{basis[0].x, basis[0].y, basis[0].z},
                {basis[1].x, basis[1].y, basis[1].z},
                {basis[2].x, basis[2].y, basis[2].z}};
    }

    void turn(float horizontal, float vertical) {
        if (horizontal == 0 && vertical == 0) {
            return;
        }
        // Los giros se aplican en el marco del piloto, incluso sobre un polo.
        attitude = glm::normalize(attitude * glm::angleAxis(-vertical, glm::vec3{1, 0, 0}) *
                                  glm::angleAxis(horizontal, glm::vec3{0, 0, 1}));
        const auto inward = axes().forward;
        const float planar = std::hypot(inward.x, inward.y);
        elevation = std::atan2(-inward.z, planar);
        if (planar > 1.0e-6f) {
            azimuth = std::atan2(-inward.x, inward.y);
        }
    }

  private:
    glm::quat attitude;
};
}
