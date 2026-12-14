#pragma once
#include "Game3D.h"
#include <cmath>

namespace galaga::flight {
using Point3 = FlightVector;
inline constexpr float FormationHalfWidth = 5.3f;
inline constexpr float LayerSpacing = 2.65f;
inline constexpr int VolumeLayers = 3;

inline bool hasLayers(FormationShape shape) {
    return shape == FormationShape::Prism || shape == FormationShape::Pyramid;
}

inline bool occupiedFormationSlot(FormationShape shape, int row, int column, int side, int layer) {
    const int inset = std::min({row, column, side - 1 - row, side - 1 - column});
    if (shape == FormationShape::Prism) {
        if (layer != 1) {
            return inset == 0;
        }
        const bool edgeRow = row == 0 || row == side - 1;
        const bool edgeColumn = column == 0 || column == side - 1;
        return edgeRow && edgeColumn;
    }
    return shape != FormationShape::Pyramid || layer == 0 || inset == layer;
}

inline Point3 formationSlot(FormationShape shape, int row, int column, int side, int layer) {
    const float middle = (side - 1) * 0.5f;
    const float spacing = FormationHalfWidth / middle;
    const auto center = Game3D::FormationCenter;
    float height = 0.0f;
    if (hasLayers(shape)) {
        height = (layer - 1) * LayerSpacing;
    }
    float offset = 0.0f;
    if (shape == FormationShape::Chevron) {
        offset = 2.0f * std::abs(column - middle) / middle - 1.0f;
    } else if (shape == FormationShape::Steps) {
        offset = 2.0f * static_cast<float>(column / 2) / ((side - 1) / 2) - 1.0f;
    }
    return {center.x + (column - middle) * spacing, center.y + (row - middle) * spacing + 1.45f * offset,
            center.z + height + 0.42f * offset};
}

inline Point3 classicFormationSlot(FormationShape shape, int row, int column, int side) {
    const float middle = (side - 1) * 0.5f;
    const float x = (column - middle) * 2.6f;
    // Levantamos cada fila según su profundidad para que se vean las
    // naves interiores desde la cámara de persecución. Las cinco filas
    // caben en el recorrido vertical del jugador, incluso al balancearse.
    const float rowFraction = static_cast<float>(row) / (side - 1);
    const float depth = 14.0f + 3.2f * row;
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

inline Point3
weightedSum(Point3 p0, Point3 p1, Point3 p2, Point3 p3, float w0, float w1, float w2, float w3) {
    return {w0 * p0.x + w1 * p1.x + w2 * p2.x + w3 * p3.x, w0 * p0.y + w1 * p1.y + w2 * p2.y + w3 * p3.y,
            w0 * p0.z + w1 * p1.z + w2 * p2.z + w3 * p3.z};
}

inline Point3 bezier(Point3 start, Point3 handle1, Point3 handle2, Point3 end, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const float s = 1.0f - t;
    return weightedSum(start, handle1, handle2, end, s * s * s, 3 * s * s * t, 3 * s * t * t, t * t * t);
}

inline constexpr float WarningSeconds = 0.8f;
inline constexpr float LaunchStagger = 0.35f;
inline constexpr float OrbitalLaunchStagger = 0.7f;
inline constexpr float JoinSeconds = 1.55f;
inline constexpr float GateReferenceSeconds = 0.92f;
inline constexpr float OutboundSeconds = 1.84f;
inline constexpr float InboundSeconds = 2.76f;
inline constexpr float DiveSeconds = JoinSeconds + OutboundSeconds;
inline constexpr float ReturnSeconds = InboundSeconds + JoinSeconds;

inline glm::vec3 coordinates(Point3 point) {
    return {point.x, point.y, point.z};
}

// En una puerta fijamos la velocidad de las dos curvas con los mismos vecinos.
// 0,92 s es la referencia de la puerta, no la duración de cada tramo.
inline glm::vec3 gateVelocity(const AttackRoute& path, int gate) {
    const auto previous = coordinates(path.points[gate - 1]);
    const auto next = coordinates(path.points[gate + 1]);
    return (next - previous) / (2.0f * GateReferenceSeconds);
}

// Hermite cúbica. Interpolamos entre los extremos y respetamos sus dos
// derivadas. La misma fórmula sirve para la posición XYZ y para el reloj.
template <class Value>
inline Value hermite(Value start, Value end, Value startSlope, Value endSlope, float u) {
    const float remaining = 1.0f - u;
    const float progress = u * u * (3.0f - 2.0f * u);
    const Value straight = start + progress * (end - start);
    return straight + u * remaining * (remaining * startSlope - u * endSlope);
}

inline glm::vec3 catmullRom(const AttackRoute& path, int leg, float u) {
    const auto start = coordinates(path.points[leg + 1]);
    const auto end = coordinates(path.points[leg + 2]);
    const float span = path.interval[leg];
    return hermite(start, end, span * path.tangent[leg], span * path.tangent[leg + 1], u);
}

inline void prepareTangents(AttackRoute& path) {
    // Catmull-Rom centrípeta. La distancia entre nudos es la raíz de la
    // longitud de la cuerda. El mínimo protege dos puntos coincidentes.
    std::array<glm::vec3, AttackRoute::Legs> secant;
    for (int leg = 0; leg < AttackRoute::Legs; ++leg) {
        const auto chord = coordinates(path.points[leg + 2]) - coordinates(path.points[leg + 1]);
        path.interval[leg] = std::sqrt(std::max(glm::length(chord), 0.0001f));
        secant[leg] = chord / path.interval[leg];
    }
    for (int knot = 1; knot < AttackRoute::Legs; ++knot) {
        const float left = path.interval[knot - 1];
        const float right = path.interval[knot];
        path.tangent[knot] = (right * secant[knot - 1] + left * secant[knot]) / (left + right);
    }

    // Alargar la tangente geométrica da espacio para girar en las puertas.
    // El reloj ajustará la rapidez para enlazar con la Bézier.
    const auto gateTangent = [&](int gate, int leg) {
        const auto velocity = gateVelocity(path, gate);
        const float speed = std::max(glm::length(velocity), 0.0001f);
        return (velocity / speed) * path.interval[leg];
    };
    path.tangent.front() = gateTangent(1, 0);
    path.tangent.back() = gateTangent(6, 4);
}

// Peso de cada intervalo = longitud recorrida + coste del giro.
// Normalizamos por separado la ida y la vuelta para que el blanco y el
// regreso conserven sus tiempos, aunque cambie la forma de la ruta.
inline void distributeTime(AttackRoute& path, int first, int last, float seconds) {
    float total = 0.0f;
    for (int i = first + 1; i <= last; ++i) {
        total += path.time[i];
    }
    for (int i = first + 1; i <= last; ++i) {
        const float fraction = path.time[i] / total;
        path.time[i] = path.time[i - 1] + seconds * fraction;
    }
    path.time[last] = path.time[first] + seconds;
}

inline glm::vec3 directionAt(const AttackRoute& path, int leg, float u) {
    // Derivada de la cúbica de Hermite en u. Solo interesa la dirección.
    const auto chord = coordinates(path.points[leg + 2]) - coordinates(path.points[leg + 1]);
    const auto start = path.interval[leg] * path.tangent[leg];
    const auto end = path.interval[leg] * path.tangent[leg + 1];
    return 6.0f * u * (1.0f - u) * chord + (1.0f - u) * (1.0f - 3.0f * u) * start +
           u * (3.0f * u - 2.0f) * end;
}

inline void prepareClock(AttackRoute& path, float turnCost) {
    // Una sola tabla por fila, calculada al dar el aviso.
    const int steps = path.stepsPerLeg;
    const int target = 2 * steps;
    const int last = AttackRoute::Legs * steps;
    path.time.resize(last + 1);
    path.rate.resize(last + 1);
    glm::vec3 previous = coordinates(path.points[1]);
    glm::vec3 heading = path.tangent.front();
    for (int i = 1; i <= last; ++i) {
        const int leg = (i - 1) / steps;
        const float u = static_cast<float>(i - leg * steps) / steps;
        const auto position = catmullRom(path, leg, u);
        const auto direction = directionAt(path, leg, u);
        const float distance = glm::distance(position, previous);
        const float sine = glm::length(glm::cross(heading, direction));
        const float cosine = glm::dot(heading, direction);
        const float turn = std::atan2(sine, cosine);
        path.time[i] = std::max(distance, 0.001f) + turnCost * turn;
        previous = position;
        heading = direction;
    }
    distributeTime(path, 0, target, OutboundSeconds);
    distributeTime(path, target, last, InboundSeconds);

    // Media armónica de las velocidades de avance a ambos lados de cada
    // muestra. Usamos la misma en ambos tramos para conservar C¹ en el tiempo.
    for (int i = 1; i < last; ++i) {
        const float left = path.interval[(i - 1) / steps] / steps;
        const float right = path.interval[i / steps] / steps;
        const float before = (path.time[i] - path.time[i - 1]) / left;
        const float after = (path.time[i + 1] - path.time[i]) / right;
        path.rate[i] = 2.0f / (before + after);
    }
    path.rate.front() = glm::length(gateVelocity(path, 1)) / path.interval.front();
    path.rate.back() = glm::length(gateVelocity(path, 6)) / path.interval.back();
}

inline AttackRoute prepareRoute(const std::array<Point3, 8>& points, int stepsPerLeg, float turnCost) {
    AttackRoute path;
    path.points = points;
    path.stepsPerLeg = stepsPerLeg;
    prepareTangents(path);
    prepareClock(path, turnCost);
    return path;
}

struct BlockFace {
    int x, y, z = 0;
    BlockFace right() const { return {-y, x}; }
    int index(const Enemy& enemy) const {
        return x * enemy.column + y * enemy.row + z * enemy.layer;
    }
};

inline BlockFace horizontalFace(Point3 pilot) {
    const float dx = pilot.x - Game3D::FormationCenter.x;
    const float dy = pilot.y - Game3D::FormationCenter.y;
    // Justo en el polo la proyección del piloto se reduce a un punto.
    // Usamos la fila 0 como referencia para que el redondeo no cambie de borde.
    if (std::hypot(dx, dy) < 0.001f) {
        return {0, -1};
    }
    BlockFace front{};
    if (std::abs(dx) > std::abs(dy)) {
        front.x = 1;
        if (dx < 0) {
            front.x = -1;
        }
    } else {
        front.y = 1;
        if (dy < 0) {
            front.y = -1;
        }
    }
    return front;
}

inline BlockFace attackFace(Point3 pilot, int group, bool layered) {
    const BlockFace front = horizontalFace(pilot);
    const BlockFace right = front.right();
    if (group == 1) {
        return right;
    }
    if (group == 2) {
        return {-right.x, -right.y};
    }
    // Solo el turno frontal de un volumen puede salir por el techo o la base.
    // Desde 60° de elevación, |dz| alcanza tan(60°) veces la distancia en XY.
    const auto center = Game3D::FormationCenter;
    const float horizontal = std::hypot(pilot.x - center.x, pilot.y - center.y);
    const float dz = pilot.z - center.z;
    if (layered && std::abs(dz) > 0.0f && std::abs(dz) >= std::sqrt(3.0f) * horizontal) {
        if (dz > 0.0f) {
            return {0, 0, 1};
        }
        return {0, 0, -1};
    }
    return front;
}

inline float departureEnd(int group, bool exitRight) {
    // En los laterales despega primero el puesto más próximo a la cara del piloto.
    if (group == 2 || (group == 0 && exitRight)) {
        return 1.0f;
    }
    return -1.0f;
}

inline std::array<Point3, 8> sideWaypoints(Point3 pilot, BlockFace face, int group, bool exitRight,
                                         bool layered, float lineZ) {
    const auto center = Game3D::FormationCenter;
    const BlockFace across = face.right();
    const float end = departureEnd(group, exitRight);
    float above = 1.0f;
    if (pilot.z < center.z) {
        above = -1.0f;
    }

    // Si el piloto está cerca de la altura de la fila, la puerta queda por
    // fuera de las capas. Así hay espacio para virar tras reunirse.
    float gateZ = lineZ;
    if (!layered) {
        gateZ = center.z - above * 9.0f;
    }
    if (layered && lineZ != center.z && std::abs(pilot.z - lineZ) < 9.0f) {
        const float outward = std::copysign(1.0f, lineZ - center.z);
        gateZ = pilot.z + outward * 9.0f;
    }
    const auto gate = [&](float along) {
        const float outward = FormationHalfWidth + 8.5f;
        return Point3{center.x + outward * face.x + along * 2.0f * across.x,
                      center.y + outward * face.y + along * 2.0f * across.y, gateZ};
    };
    const Point3 leave = gate(end);
    float dockEnd = end;
    if (group == 0) {
        dockEnd = -end;
    }
    const Point3 dock = gate(dockEnd);
    const auto bearing = [&](Point3 point) { return std::atan2(point.y - center.y, point.x - center.x); };
    const auto orbitPoint = [&](float angle, float radius, float z) {
        return Point3{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius, z};
    };
    constexpr float fullTurn = 6.2831853f;
    const float aim = bearing(pilot);
    const float toward = std::remainder(aim - bearing(leave), fullTurn);
    float winding = 1.0f;
    if (toward < 0.0f) {
        winding = -1.0f;
    }
    const float pilotRadius = std::hypot(pilot.x - center.x, pilot.y - center.y);
    const float gateRadius = std::hypot(leave.x - center.x, leave.y - center.y);
    const float meanRadius = (gateRadius + pilotRadius) * 0.5f;
    const Point3 approach =
        orbitPoint(aim - winding * std::clamp(std::abs(toward) * 0.5f, 0.62f, 1.25f),
                   std::max(gateRadius + 4.0f, meanRadius + 3.5f), (leave.z + pilot.z) * 0.5f + above * 4.2f);

    // Si la puerta de regreso queda justo detrás del blanco, completamos otra
    // vuelta en el mismo sentido. Un viraje cerrado juntaría a las seguidoras.
    float returnArc = std::fmod(winding * (bearing(dock) - aim) + fullTurn, fullTurn);
    if (returnArc < 1.55f) {
        returnArc += fullTurn;
    }
    const float clearance = std::max(0.0f, returnArc - 4.5f) * 2.0f;
    const Point3 flyPast = orbitPoint(aim + winding * returnArc / 3.0f,
                                      std::max(FormationHalfWidth + 10.0f, pilotRadius + 3.0f) + clearance,
                                      pilot.z - above * 2.7f);
    float returnRadius = std::max(gateRadius, meanRadius) + 4.0f + clearance;
    if (layered) {
        returnRadius += 2.0f;
    }
    const float returnBearing = aim + winding * returnArc * 2.0f / 3.0f;
    const Point3 returning = orbitPoint(returnBearing, returnRadius, dock.z - above * 5.5f);
    // Catmull–Rom utiliza estos dos controles para fijar la tangente en las puertas.
    const Point3 before{approach.x - 12.0f * face.x, approach.y - 12.0f * face.y, approach.z};
    Point3 after{returning.x - 12.0f * face.x, returning.y - 12.0f * face.y, returning.z};
    if (!layered) {
        after.z += above * 5.0f;
    }
    return {before, leave, approach, pilot, flyPast, returning, dock, after};
}

inline std::array<Point3, 8> polarWaypoints(Point3 pilot, BlockFace face, bool exitRight) {
    const auto center = Game3D::FormationCenter;
    const auto edge = horizontalFace(pilot);
    const auto across = edge.right();
    const float end = departureEnd(0, exitRight);
    // La misma maniobra sobre el techo o bajo la base. Medimos la altura
    // hacia fuera y giramos alrededor del piloto en el plano de la capa.
    const float gateHeight = LayerSpacing + 8.5f;
    const float pilotHeight = std::abs(pilot.z - center.z);
    const auto waypoint = [&](Point3 origin, float along, float depth, float height) {
        return Point3{origin.x + end * along * across.x + depth * edge.x,
                      origin.y + end * along * across.y + depth * edge.y, center.z + face.z * height};
    };
    // Apartamos las puertas de la vertical del piloto. Así, incluso en el polo,
    // la primera nave tiene espacio para girar sin volver sobre las que la siguen.
    const Point3 middle{(center.x + pilot.x) * 0.5f, (center.y + pilot.y) * 0.5f, center.z};
    const float turnHeight = (gateHeight + pilotHeight) * 0.5f + 4.0f;
    const Point3 leave = waypoint(center, 5.0f, -8.0f, gateHeight);
    const Point3 approach = waypoint(middle, 8.0f, 0.0f, turnHeight);
    const Point3 flyPast = waypoint(middle, -8.0f, 0.0f, turnHeight);
    const Point3 returning = waypoint(center, -10.0f, -8.0f, gateHeight + 4.0f);
    const Point3 dock = waypoint(center, -5.0f, -8.0f, gateHeight);
    // Los dos controles auxiliares hacen vertical la tangente en ambas puertas.
    Point3 before = approach;
    Point3 after = returning;
    before.z -= 12.0f * face.z;
    after.z -= 12.0f * face.z;
    return {before, leave, approach, pilot, flyPast, returning, dock, after};
}

inline AttackRoute makeBlockRoute(Point3 pilot, int group, bool exitRight, bool layered, float lineZ) {
    const auto face = attackFace(pilot, group, layered);
    std::array<Point3, 8> points;
    if (face.z != 0) {
        points = polarWaypoints(pilot, face, exitRight);
    } else {
        points = sideWaypoints(pilot, face, group, exitRight, layered, lineZ);
    }
    // En órbita damos a cada radián de giro el tiempo de recorrer diez unidades.
    constexpr int stepsPerLeg = 16;
    constexpr float turnCost = 10.0f;
    auto route = prepareRoute(points, stepsPerLeg, turnCost);
    route.outward = {static_cast<float>(face.x), static_cast<float>(face.y), static_cast<float>(face.z)};
    return route;
}

inline AttackRoute makeAttackRoute(float side, Point3 target, bool depthColumn = false) {
    // Toda la fila apunta al lugar que ocupaba el jugador durante el aviso.
    // La fila inferior vuelve por el flanco opuesto. Una columna lateral
    // vuelve por su propio borde para no cruzar los puestos que siguen ocupados.
    // El viraje gana altura si el blanco vuela bajo y la pierde si vuela alto.
    // Así hay espacio para girar sin que el siguiente alcance a su compañero.
    float vertical = 1.0f;
    if (target.z > 0.7f) {
        vertical = -1.0f;
    }

    float controlY = 17.0f;
    Point3 leave{side * 7.0f, 9.5f, 4.25f};
    float turnX = -side * 8.5f;
    float dockSide = -side;
    float dockWidth = 7.0f;
    if (depthColumn) {
        controlY = 20.0f;
        leave = {side * 11.0f, 10.5f, -2.0f};
        turnX = -side * 6.5f;
        dockSide = side;
        dockWidth = 11.0f;
    }

    // side vale −1 a la izquierda y +1 a la derecha.
    const Point3 before{side * 6.0f, controlY, 1.1f};
    const Point3 approach{side * 6.2f + target.x * 0.25f, 4.0f, 0.9f + target.z * 0.6f};
    const float passX = std::clamp(target.x - side * 5.0f, -10.5f, 10.5f);
    const Point3 flyPast{passX, target.y + 0.5f, target.z + vertical * 3.8f};
    const Point3 returning{turnX, 4.0f, target.z + vertical * 4.8f};
    const Point3 dock{dockSide * dockWidth, 9.5f, 3.0f};
    const Point3 after{dockSide * 4.0f, controlY, 3.5f};
    // El circuito clásico es más corto y las naves salen con menos separación.
    constexpr int stepsPerLeg = 6;
    constexpr float turnCost = 1.0f;
    return prepareRoute({before, leave, approach, target, flyPast, returning, dock, after}, stepsPerLeg,
                        turnCost);
}

inline Point3 columnPosition(const AttackRoute& path, float seconds) {
    if (path.time.empty() || seconds <= 0.0f) {
        return path.points[1];
    }
    if (seconds >= path.time.back()) {
        return path.points[6];
    }

    // Buscamos las dos muestras que rodean este instante. La interpolación
    // del reloj da el parámetro u de la curva, sin saltar de muestra en muestra.
    const auto next = std::upper_bound(path.time.begin(), path.time.end(), seconds);
    const int i = static_cast<int>(next - path.time.begin()) - 1;
    const float duration = path.time[i + 1] - path.time[i];
    const float fraction = (seconds - path.time[i]) / duration;
    const int steps = path.stepsPerLeg;
    const int leg = i / steps;
    const float scale = duration * steps / path.interval[leg];
    const float progress = hermite(0.0f, 1.0f, path.rate[i] * scale, path.rate[i + 1] * scale, fraction);
    const float u = ((i % steps) + progress) / steps;
    const auto p = catmullRom(path, leg, u);
    return {p.x, p.y, p.z};
}

inline Point3 dockingHandle(const AttackRoute& path, int gate, float direction, float degree = 3.0f) {
    // En el extremo de una Bézier de grado n, v = n (G − H) / duración.
    const auto offset = gateVelocity(path, gate) * (JoinSeconds / degree);
    const auto handle = coordinates(path.points[gate]) + direction * offset;
    return {handle.x, handle.y, handle.z};
}

inline Point3 orbitalDocking(const AttackRoute& path, int gate, Point3 slot, float direction, float t) {
    // El control adicional separa la nave perpendicularmente al borde antes
    // de converger con la fila. El último control conserva la tangente de la puerta.
    const auto face = path.outward;
    const Point3 outside{slot.x + 4.5f * face.x, slot.y + 4.5f * face.y, slot.z + 4.5f * face.z};
    const auto handle = dockingHandle(path, gate, direction, 4.0f);
    t = std::clamp(t, 0.0f, 1.0f);
    const Point3 a = bezier(slot, slot, outside, handle, t);
    const Point3 b = bezier(slot, outside, handle, path.points[gate], t);
    return weightedSum(a, b, {}, {}, 1.0f - t, t, 0.0f, 0.0f);
}

inline Point3 divePosition(const AttackRoute& path, Point3 departure, float seconds, bool orbital = false) {
    if (seconds >= JoinSeconds) {
        return columnPosition(path, seconds - JoinSeconds);
    }
    if (orbital) {
        return orbitalDocking(path, 1, departure, -1.0f, seconds / JoinSeconds);
    }
    return bezier(departure, departure, dockingHandle(path, 1, -1.0f), path.points[1], seconds / JoinSeconds);
}

inline Point3 returnPosition(const AttackRoute& path, Point3 slot, float seconds, bool orbital = false) {
    if (seconds < InboundSeconds) {
        return columnPosition(path, seconds + OutboundSeconds);
    }
    const float t = (seconds - InboundSeconds) / JoinSeconds;
    if (orbital) {
        return orbitalDocking(path, 6, slot, 1.0f, 1.0f - t);
    }
    return bezier(path.points[6], dockingHandle(path, 6, 1.0f), slot, slot, t);
}
}
