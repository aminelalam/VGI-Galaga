#pragma once

namespace {
Game3D enterBossArena(Difficulty mode) {
    Game3D game;
    game.selectDifficulty(mode);
    game.startRun(42);
    game.level = 3;
    game.phase = Phase::Upgrade;
    game.skipUpgrade();
    return game;
}

void checkBossAttacks() {
    bool beltHitAllAngles = true, polesSafe = true, polarHit = true, equatorSafe = true;
    for (float longitude : {0.0f, 1.5708f, 3.1416f, -1.5708f}) {
        for (float latitude : {0.0f, 0.82f, -0.82f}) {
            auto game = enterBossArena(Difficulty::Normal);
            Input place;
            place.orbitYaw = longitude;
            game.update(place);
            place.orbitYaw = 0;
            place.orbitPitch = latitude;
            game.update(place);
            while (game.bossWave.phase != BossWavePhase::Rest) {
                game.update({});
            }
            if (latitude == 0) {
                beltHitAllAngles &= game.bossWave.touched && game.health == 78.0f;
            } else {
                polesSafe &= !game.bossWave.touched && game.health == 100.0f;
            }
            while (game.bossWave.pattern != BossWavePattern::PolarCaps) {
                game.update({});
            }
            while (game.bossWave.phase != BossWavePhase::Rest) {
                game.update({});
            }
            if (latitude == 0) {
                equatorSafe &= !game.bossWave.touched;
            } else {
                polarHit &= game.bossWave.touched;
            }
        }
    }
    check(beltHitAllAngles && polesSafe,
          "equatorial pulse hits once at every longitude and leaves both poles safe");
    check(polarHit && equatorSafe, "polar pulse covers both caps and leaves the equator safe");

    const BossWave wave;
    check(wave.crosses(8.0f, 18.0f, 16.0f, 10.0f, 0.0f, 0.0f, Game3D::PlayerRadius) &&
              !wave.crosses(8.0f, 18.0f, 16.0f, 10.0f, 0.8f, 0.8f, Game3D::PlayerRadius) &&
              wave.crosses(11.0f, 12.0f, 11.0f, 12.0f, -0.8f, 0.8f, Game3D::PlayerRadius),
          "a swept pulse respects simultaneous radial motion and crossing the equator");

    bool readable = true, survived = true, directed = true;
    for (auto mode : {Difficulty::Normal, Difficulty::Hard}) {
        for (float dt : {1.0f / 30, 1.0f / 60, 1.0f / 120}) {
            auto game = enterBossArena(mode);
            Input far;
            far.retreat = true;
            far.orbitPitch = -1.0f;
            game.update(far, dt);
            int pulses = 0;
            bool sawSalvo = false;
            for (int tick = 0; tick < int(55.0f / dt); ++tick) {
                const auto before = game.bossWave.phase;
                auto input = pilot(game);
                // Se prolonga el combate sin tocar la vida ni conceder inmunidad.
                input.fire = input.special = false;
                input.retreat = true;
                game.update(input, dt);
                if (game.bossWave.phase == BossWavePhase::Expanding && before != BossWavePhase::Expanding) {
                    ++pulses;
                    readable &= before == BossWavePhase::Warning && game.stageTime >= BossWave::WarningTime;
                }
                survived &= game.phase == Phase::Playing && game.damageFlash == 0;
                if (!game.bullets.empty()) {
                    sawSalvo = true;
                }
            }
            directed &= sawSalvo && pulses >= 7;
        }
    }
    check(readable && directed, "the first boss telegraphs its pulses and alternates with aimed volleys");
    check(survived,
          "keyboard evasion survives 55 seconds at maximum radius on both difficulties and three step rates");
}
}
