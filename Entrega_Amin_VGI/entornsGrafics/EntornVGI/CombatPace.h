#pragma once
#include "Game3D.h"

namespace galaga {
// La segunda formación de cada vuelta es un paso intermedio. El tiempo de
// vuelo se acelera en toda la curva, sin cambiar sus puntos ni separar la fila.
struct CombatPace {
    int cycle, step;
    float speed;

    explicit CombatPace(const Game3D& game) {
        cycle = game.rogueMode ? game.threatCycle() - 1 : 0;
        step = 2 * cycle + (game.rogueMode && game.stage == Stage::Combat && game.wave == 2 ? 1 : 0);
        // Al principio se nota cada salto. Después crece más despacio para
        // que el piloto aún pueda esquivar un tiro y leer el inicio del picado.
        speed = std::min(2.f, 1.f + .11f * step / (1.f + .08f * step));
    }

    int hull(bool armoured) const {
        const int base = 1 + std::min(cycle + cycle / 2, 10);
        return base + (armoured ? 1 + std::min(cycle, 4) + step % 2 : 0);
    }
    int bossHull() const { return std::min(360, 64 + 56 * cycle); }
    bool aimsDuring(BossWavePhase phase) const {
        return phase == BossWavePhase::Rest || (cycle >= 1 && phase == BossWavePhase::Expanding);
    }
    int shooters() const { return 1 + (cycle >= 1) + (cycle >= 3); }
    float volleyInterval() const { return std::max(.92f, 2.3f / (1.f + .115f * step)); }
    float shotSpeed() const { return std::min(15.f, Game3D::EnemyShotSpeed * speed); }
};
}
