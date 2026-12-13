#pragma once
#include "Game3D.h"

namespace galaga {
// La segunda formación de cada vuelta es un paso intermedio. El tiempo de
// vuelo se acelera en toda la curva, sin cambiar sus puntos ni separar la fila.
struct CombatPace {
    int cycle, step;
    float speed;

    explicit CombatPace(const Game3D& game) {
        cycle = 0;
        if (game.rogueMode) {
            cycle = game.threatCycle() - 1;
        }
        step = 2 * cycle;
        const bool secondFormation = game.stage == Stage::Combat && game.wave == 2;
        if (game.rogueMode && secondFormation) {
            ++step;
        }
        // Al principio se nota cada salto. Después crece más despacio para
        // que el piloto aún pueda esquivar un tiro y leer el inicio del picado.
        const float increase = 0.11f * step / (1.0f + 0.08f * step);
        speed = std::min(2.0f, 1.0f + increase);
    }

    int hull(bool armoured) const {
        const int base = 1 + std::min(cycle + cycle / 2, 10);
        if (!armoured) {
            return base;
        }
        const int extraHull = 1 + std::min(cycle, 4) + step % 2;
        return base + extraHull;
    }
    int bossHull() const { return std::min(360, 64 + 56 * cycle); }
    bool aimsDuring(BossWavePhase phase) const {
        return phase == BossWavePhase::Rest || (cycle >= 1 && phase == BossWavePhase::Expanding);
    }
    int shooters() const {
        if (cycle >= 3) {
            return 3;
        }
        if (cycle >= 1) {
            return 2;
        }
        return 1;
    }
    float volleyInterval() const { return std::max(0.92f, 2.3f / (1.0f + 0.115f * step)); }
    float shotSpeed() const { return std::min(15.0f, Game3D::EnemyShotSpeed * speed); }
};
}
