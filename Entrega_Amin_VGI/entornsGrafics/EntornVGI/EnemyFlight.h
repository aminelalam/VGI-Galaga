#pragma once
#include "Game3D.h"
#include <cmath>

namespace galaga::flight {
using Point3 = FlightVector;

inline Point3 formationSlot(FormationShape shape, int row, int column, int side) {
    const float middle = (side - 1) * .5f;
    const float x = (column - middle) * 2.6f;
    // Levantamos cada fila según su profundidad para que se vean las
    // naves interiores desde la cámara de persecución. Las cinco filas
    // caben en el recorrido vertical del jugador, incluso al balancearse.
    const float rowFraction = static_cast<float>(row) / (side - 1);
    const float depth = 14.f + 3.2f * row;
    const float baseZ = -2.9f;
    switch (shape) {
    case FormationShape::Chevron: {
        const float wing = std::abs(column - middle) / middle;
        return {x, depth + 4.2f * wing, baseZ + 4.7f * rowFraction + 2.5f * wing};
    }
    case FormationShape::Steps: {
        const float step = static_cast<float>(column / 2) / ((side - 1) / 2);
        return {x, depth + 3.4f * step, baseZ + 4.9f * rowFraction + 2.3f * step};
    }
    default:
        return {x, depth, baseZ + 7.2f * rowFraction};
    }
}

inline Point3 weightedSum(Point3 p0, Point3 p1, Point3 p2, Point3 p3,
                          float w0, float w1, float w2, float w3) {
    return {w0 * p0.x + w1 * p1.x + w2 * p2.x + w3 * p3.x,
            w0 * p0.y + w1 * p1.y + w2 * p2.y + w3 * p3.y,
            w0 * p0.z + w1 * p1.z + w2 * p2.z + w3 * p3.z};
}

inline Point3 bezier(Point3 start, Point3 handle1, Point3 handle2, Point3 end, float t) {
    t = std::clamp(t, 0.f, 1.f);
    const float s = 1.f - t;
    return weightedSum(start, handle1, handle2, end, s*s*s, 3*s*s*t, 3*s*t*t, t*t*t);
}

// Un tramo uniforme interpola P1 y P2. Los puntos vecinos fijan las tangentes
// (P2 - P0)/2 y (P3 - P1)/2, también en la coordenada de profundidad.
inline Point3 catmullRom(Point3 p0, Point3 p1, Point3 p2, Point3 p3, float t) {
    t = std::clamp(t, 0.f, 1.f);
    const float t2 = t*t, t3 = t2*t;
    return weightedSum(p0, p1, p2, p3, (-t3 + 2*t2 - t)*.5f, (3*t3 - 5*t2 + 2)*.5f,
                       (-3*t3 + 4*t2 + t)*.5f, (t3 - t2)*.5f);
}

inline constexpr float WarningSeconds = .8f, LaunchStagger = .35f;
inline constexpr float JoinSeconds = 1.55f, LegSeconds = .92f;
inline constexpr float DiveSeconds = JoinSeconds + 2 * LegSeconds;
inline constexpr float ReturnSeconds = 3 * LegSeconds + JoinSeconds;

inline AttackRoute makeAttackRoute(float side, Point3 target, bool depthColumn = false) {
    // Toda la fila apunta al lugar que ocupaba el jugador durante el aviso.
    // La fila inferior vuelve por el flanco opuesto. Una columna lateral
    // vuelve por su propio borde para no cruzar los puestos que siguen ocupados.
    // El viraje gana altura si el blanco vuela bajo y la pierde si vuela alto.
    // Así hay espacio para girar sin que el siguiente alcance a su compañero.
    const float vertical = target.z > .7f ? -1.f : 1.f;
    const float dockSide = depthColumn ? side : -side;
    return {{
        {side * 6.f, depthColumn ? 20.f : 17.f, 1.1f},  // Control anterior al punto de reunión.
        depthColumn ? Point3{side * 11.f, 10.5f, -2.f} : Point3{side * 7.f, 9.5f, 4.25f},
        {side * 6.2f + target.x * .25f, 4.f, .9f + target.z * .6f},
        target,
        {std::clamp(target.x - side * 5.f, -10.5f, 10.5f), target.y + .5f, target.z + vertical * 3.8f},
        {-side * (depthColumn ? 6.5f : 8.5f), 4.f, target.z + vertical * 4.8f},
        {dockSide * (depthColumn ? 11.f : 7.f), 9.5f, 3.f},
        {dockSide * 4.f, depthColumn ? 20.f : 17.f, 3.5f}  // Control posterior a la separación.
    }};
}

inline Point3 columnPosition(const AttackRoute& path, float seconds) {
    const float progress = std::clamp(seconds / LegSeconds, 0.f, 5.f);
    const int i = std::min(static_cast<int>(progress), 4);
    return catmullRom(path[i], path[i+1], path[i+2], path[i+3], progress - i);
}

inline Point3 dockingHandle(const AttackRoute& path, int gate, float direction) {
    // En Catmull–Rom la velocidad en el nudo es (siguiente - anterior)/(2·duración).
    // Un extremo Bézier tiene velocidad 3·(extremo - control)/duración.
    // Al igualarlas, la nave conserva velocidad y rumbo al entrar y salir de la fila.
    const float factor = direction * JoinSeconds / (6.f * LegSeconds);
    return weightedSum(path[gate], path[gate+1], path[gate-1], {}, 1.f, factor, -factor, 0.f);
}

inline Point3 divePosition(const AttackRoute& path, Point3 departure, float seconds) {
    if (seconds >= JoinSeconds) return columnPosition(path, seconds - JoinSeconds);
    return bezier(departure, departure, dockingHandle(path, 1, -1.f), path[1], seconds / JoinSeconds);
}

inline Point3 returnPosition(const AttackRoute& path, Point3 slot, float seconds) {
    if (seconds < 3 * LegSeconds) return columnPosition(path, seconds + 2 * LegSeconds);
    return bezier(path[6], dockingHandle(path, 6, 1.f), slot, slot, (seconds - 3 * LegSeconds) / JoinSeconds);
}
}
