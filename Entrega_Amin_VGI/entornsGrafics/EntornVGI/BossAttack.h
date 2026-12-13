#pragma once
#include <algorithm>
#include <cmath>

namespace galaga {
enum class BossWavePhase { Warning, Expanding, Rest };
enum class BossWavePattern { EquatorialBelt, PolarCaps };

struct BossWave {
    static constexpr float WarningTime = 1.55f;
    static constexpr float RestTime = 2.8f;
    static constexpr float AimedShotTime = 0.60f;
    static constexpr float StartRadius = 2.5f;
    static constexpr float EndRadius = 24.0f;
    static constexpr float HalfWidth = 0.28f;

    BossWavePhase phase = BossWavePhase::Warning;
    BossWavePattern pattern = BossWavePattern::EquatorialBelt;
    float age = 0, radius = StartRadius;
    bool touched = false;

    // Con la latitud medida desde el ecuador, el mismo límite sirve a cualquier
    // longitud. El dibujo y la colisión leen esta única definición del borde.
    float edgeLatitude() const {
        if (pattern == BossWavePattern::EquatorialBelt) {
            return 0.32f;
        }
        return 0.50f;
    }

    bool dangerous(float elevation, float orbitRadius, float hullRadius) const {
        const float hullAngle = std::asin(std::clamp(hullRadius / orbitRadius, 0.0f, 1.0f));
        if (pattern == BossWavePattern::EquatorialBelt) {
            return std::abs(elevation) <= edgeLatitude() + hullAngle;
        }
        return std::abs(elevation) >= edgeLatitude() - hullAngle;
    }

    bool crosses(float oldFront,
                 float newFront,
                 float oldR,
                 float newR,
                 float oldLatitude,
                 float newLatitude,
                 float hullRadius) const {
        // Durante este paso el centro de la nave y el frente pueden moverse a
        // la vez. Calculamos qué fracción del paso ocupan la misma franja radial.
        const float halfWidth = HalfWidth + hullRadius;
        const float d0 = oldR - oldFront, d1 = newR - newFront;
        if (std::min(d0, d1) > halfWidth || std::max(d0, d1) < -halfWidth) {
            return false;
        }
        float enter = 0, leave = 1;
        if (std::abs(d1 - d0) > 1e-6f) {
            const float t1 = (-halfWidth - d0) / (d1 - d0);
            const float t2 = (halfWidth - d0) / (d1 - d0);
            enter = std::clamp(std::min(t1, t2), 0.0f, 1.0f);
            leave = std::clamp(std::max(t1, t2), 0.0f, 1.0f);
        }
        const float first = oldLatitude + (newLatitude - oldLatitude) * enter;
        const float last = oldLatitude + (newLatitude - oldLatitude) * leave;
        // Dos latitudes seguras de signos opuestos cruzan el cinturón ecuatorial.
        if (pattern == BossWavePattern::EquatorialBelt && first * last <= 0) {
            return true;
        }
        return dangerous(first, oldR + (newR - oldR) * enter, hullRadius) ||
               dangerous(last, oldR + (newR - oldR) * leave, hullRadius);
    }
};
}
