#pragma once

// Se incluye después del piloto de Game3DTests: el piloto localiza el hueco
// mirando las rocas y solo entrega acciones del teclado a la simulación.
namespace {
struct ObservedMeteorWall {
    Vec2 center;
    float openingRadius;
    float cornerRockRadius;
};

std::vector<ObservedMeteorWall>
flyMeteorCorridors(std::uint32_t seed, Difficulty mode, int lastSector, bool& crossedIntact) {
    Game3D game;
    game.selectDifficulty(mode);
    game.startRun(seed);
    std::vector<ObservedMeteorWall> walls;
    crossedIntact = true;
    int lastRockId = -1;
    while (game.level <= lastSector && game.phase != Phase::Defeat) {
        if (game.phase == Phase::Upgrade) {
            game.skipUpgrade();
            continue;
        }
        if (game.stage != Stage::Evasion) {
            for (auto& enemy : game.enemies) {
                enemy.alive = false;
            }
            game.update({});
            continue;
        }
        game.update(pilot(game));
        crossedIntact &= game.damageFlash == 0;
        if (game.obstacles.empty() || game.obstacles.back().id <= lastRockId) {
            continue;
        }
        lastRockId = game.obstacles.back().id;
        const float wallY = game.obstacles.back().pos.y;
        const Vec2 center = openingAt(game, wallY);
        float freeRadius = 1000.0f;
        for (const auto& rock : game.obstacles) {
            if (std::abs(rock.pos.y - wallY) > 0.01f) {
                continue;
            }
            const float distance = std::hypot(center.x - rock.pos.x, center.y - rock.z);
            freeRadius = std::min(freeRadius, distance - rock.radius);
        }
        walls.push_back({center, freeRadius, game.obstacles.back().radius});
    }
    crossedIntact &= game.level == lastSector + 1 && game.health == game.maxHealth;
    return walls;
}

void checkMeteorWalls() {
    bool firstIntact, repeatIntact, otherIntact, hardIntact;
    const auto first = flyMeteorCorridors(78, Difficulty::Normal, 7, firstIntact);
    const auto repeat = flyMeteorCorridors(78, Difficulty::Normal, 7, repeatIntact);
    const auto other = flyMeteorCorridors(728, Difficulty::Normal, 7, otherIntact);
    const auto hard = flyMeteorCorridors(78, Difficulty::Hard, 7, hardIntact);
    check(firstIntact && repeatIntact && otherIntact && hardIntact,
          "ordinary inputs clear successive meteor corridors intact on normal and hard");
    check(first.size() >= 8 && repeat.size() == first.size() && other.size() == first.size(),
          "observed at least four walls per corridor");
    bool identical = true, different = false, narrows = true;
    for (std::size_t i = 0; i < first.size(); ++i) {
        const auto& a = first[i];
        const auto& b = repeat[i];
        identical &=
            a.center.x == b.center.x && a.center.y == b.center.y && a.cornerRockRadius == b.cornerRockRadius;
        different |= std::hypot(a.center.x - other[i].center.x, a.center.y - other[i].center.y) > 0.25f;
        narrows &=
            a.openingRadius >= 0.76f - 0.001f && (i == 0 || a.openingRadius < first[i - 1].openingRadius);
    }
    check(identical && different, "the seed repeats the wall geometry and another seed changes the route");
    check(narrows && !hard.empty() && hard.front().openingRadius < first.front().openingRadius,
          "actual meteor clearance decreases across walls and sectors with room for the ship");
}
}
