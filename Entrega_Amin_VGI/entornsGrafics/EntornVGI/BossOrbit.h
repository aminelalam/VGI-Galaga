#pragma once
#include <algorithm>
#include <cmath>

namespace galaga {
struct FlightVector { float x, y, z; };

struct FlightAxes {
    FlightVector right, forward, up;

    // En una base ortonormal, cada producto escalar es la coordenada
    // sobre ese eje: derecha del piloto, profundidad y altura local.
    FlightVector toLocal(float x, float y, float z) const {
        return {right.x*x + right.y*y + right.z*z, forward.x*x + forward.y*y + forward.z*z,
                up.x*x + up.y*y + up.z*z};
    }

    FlightVector toWorld(float x, float y, float z) const {
        return {right.x*x + forward.x*y + up.x*z,
                right.y*x + forward.y*y + up.y*z,
                right.z*x + forward.z*y + up.z*z};
    }
};

// El jefe es el centro de la esfera. Con ambos ángulos a cero miramos hacia
// +Y, la misma orientación que tiene la nave al entrar en una formación.
struct BossOrbit {
    float azimuth = 0, elevation = 0, radius = 16.f;
    static constexpr float MinRadius = 7.f, MaxRadius = 22.f;
    static constexpr float MaxElevation = 1.05f;

    FlightAxes axes() const {
        const float sa = std::sin(azimuth), ca = std::cos(azimuth);
        const float se = std::sin(elevation), ce = std::cos(elevation);
        return {{ca,sa,0}, {-sa*ce,ca*ce,-se}, {-sa*se,ca*se,ce}};
    }

    void turn(float horizontal, float vertical) {
        azimuth = std::remainder(azimuth + horizontal, 6.2831853f);
        // Antes del polo sigue habiendo una derecha reconocible al arrastrar.
        elevation = std::clamp(elevation + vertical, -MaxElevation, MaxElevation);
    }
};
}
