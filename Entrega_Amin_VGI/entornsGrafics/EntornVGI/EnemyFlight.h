#pragma once
#include "Game3D.h"
#include <cmath>

namespace galaga::flight {
struct Point3 { float x, y, z; };

inline Point3 formationSlot(FormationShape shape, int row, int column, int columns) {
    const float middle = (columns - 1) * .5f;
    const float x = (column - middle) * 2.5f;
    switch (shape) {
    case FormationShape::Chevron: {
        // La punta central vuela baja y cerca. Los dos extremos se elevan
        // y se retrasan por igual, de modo que la V se lee desde la cámara.
        const float wing = std::abs(column - middle) / std::max(.5f, middle);
        return {x, 13.5f + 4.8f * row + 4.f * wing, -2.8f + 1.65f * row + 3.45f * wing};
    }
    case FormationShape::Steps: {
        // Cada pareja de columnas comparte peldaño. Dejamos margen vertical
        // en el último para que pueda alcanzarlo una nave sin mejoras.
        const float step = static_cast<float>(column / 2) / std::max(1, (columns - 1) / 2);
        return {x, 14.5f + 4.5f * row + 4.2f * step, -2.7f + 1.7f * row + 3.3f * step};
    }
    default:
        return {x, 15.f + row * 5.f, -1.8f + row * 2.7f};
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

inline Point3 divePosition(const Enemy& enemy, float t) {
    const Point3 start{enemy.start.x, enemy.start.y, enemy.startZ};
    const bool weave = enemy.pattern == DivePattern::Weave;
    const float side = enemy.pattern == DivePattern::RightArc ? 1.f : -1.f;
    // La S cruza de lado antes del final; los otros dos trazados describen
    // arcos simétricos. El blanco queda fijado al salir del aviso.
    const Point3 first{start.x + side * (weave ? 6.f : 4.f), start.y - 3.f, start.z + (weave ? -1.f : 2.7f)};
    const Point3 second{enemy.targetX - (weave ? side * 5.f : 0.f), enemy.targetY + 4.f, enemy.targetZ};
    const Point3 end{std::clamp(enemy.targetX + side * 3.f, -10.f, 10.f), enemy.targetY - 3.f, enemy.targetZ - .7f};
    return bezier(start, first, second, end, t);
}

inline Point3 returnPosition(const Enemy& enemy, Point3 slot, float t) {
    const float side = enemy.pattern == DivePattern::RightArc ? 1.f : -1.f;
    const Point3 start{enemy.start.x, enemy.start.y, enemy.startZ};
    const Point3 turn{start.x + side * 3.f, start.y - 1.f, start.z + 2.f};
    const Point3 approach{slot.x + side * 3.5f, (start.y + slot.y) * .5f, slot.z + 2.f};
    // Las columnas distan 2,5 unidades. Este punto queda a media columna
    // y un poco por delante de la fila; el siguiente es el puesto exacto.
    const Point3 opening{slot.x + side * 1.25f, slot.y - 2.f, slot.z + .5f};
    const Point3 before{start.x - side * 2.f, start.y + 4.f, start.z + .5f};
    const Point3 path[]{before, start, turn, approach, opening, slot, opening};
    // Los controles compartidos conservan la tangente al pasar de un tramo al siguiente.
    // Tras el puesto repetimos el hueco para llegar con velocidad relativa cero.
    const float progress = std::clamp(t, 0.f, 1.f) * 4.f;
    const int i = std::min(static_cast<int>(progress), 3);
    return catmullRom(path[i], path[i+1], path[i+2], path[i+3], progress - i);
}
}
