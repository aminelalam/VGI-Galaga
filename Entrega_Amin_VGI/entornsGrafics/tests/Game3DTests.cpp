#include "../EntornVGI/VerificationPilot.h"
#include "../EntornVGI/OffscreenContacts.h"
#include "EnemyFlightChecks.h"
#include "EnemyAimChecks.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace galaga;
using galaga::verification::openingAt;
using galaga::verification::pilot;
namespace {
int checks = 0;
void check(bool condition, const char* name) {
    if (!condition) {
        throw std::runtime_error(name);
    }
    ++checks;
    std::cout << "PASS " << name << '\n';
}
void ticks(Game3D& game, int count, Input input = {}) {
    for (int i = 0; i < count; ++i) {
        game.update(input);
    }
}
Game3D fixture() {
    Game3D game;
    game.reset();
    game.enemies.resize(1);
    auto& enemy = game.enemies.front();
    enemy.id = 0;
    enemy.phase = EnemyPhase::Formation;
    enemy.slot = enemy.pos = enemy.previous = {0, 7};
    enemy.slotZ = enemy.z = enemy.previousZ = 0;
    enemy.timer = 0;
    return game;
}

void checkEvasion(Game3D game) {
    std::vector<Obstacle> allRocks;
    int lastWallId = -1, openings = 0;
    Vec2 previousGap;
    float longestGapMove = 0;
    game.invulnerable = 0;
    const int lives = game.lives;
    for (int tick = 0; tick < 60 * 16 && game.stage == Stage::Evasion && game.phase == Phase::Playing;
         ++tick) {
        const int oldLives = game.lives;
        game.update(pilot(game));
        if (game.lives < oldLives) {
            std::cerr << "Evasion damage at " << game.stageTime << " player " << game.player.x << ','
                      << game.playerZ << '\n';
        }
        if (game.obstacles.empty() || game.obstacles.back().id <= lastWallId) {
            continue;
        }
        lastWallId = game.obstacles.back().id;
        const float wallY = game.obstacles.back().pos.y;
        const Vec2 gap = openingAt(game, wallY);
        check(gap.x >= -Game3D::PlayerLimitX && gap.x <= Game3D::PlayerLimitX &&
                  gap.y >= Game3D::PlayerMinZ && gap.y <= Game3D::PlayerMaxZ,
              "asteroid opening remains inside the controllable flight area");
        if (openings > 0) {
            longestGapMove =
                std::max(longestGapMove, std::hypot(gap.x - previousGap.x, gap.y - previousGap.y));
        }
        previousGap = gap;
        ++openings;
        for (const auto& obstacle : game.obstacles) {
            if (std::abs(obstacle.pos.y - wallY) < 0.1f) {
                allRocks.push_back(obstacle);
            }
        }
    }
    check(openings >= 4 && longestGapMove < 6.0f * 1.5f,
          "successive openings leave travel time after the preceding wall clears");
    check(game.stage == Stage::Combat && game.lives == lives,
          "observed openings can be flown with ordinary controls without damage or invulnerability");
    bool allThreatened = true;
    for (int column = 0; column <= 154; ++column) {
        for (int row = 0; row <= 78; ++row) {
            const float x = -Game3D::PlayerLimitX + 2 * Game3D::PlayerLimitX * column / 154;
            const float z = Game3D::PlayerMinZ + (Game3D::PlayerMaxZ - Game3D::PlayerMinZ) * row / 78;
            allThreatened &= std::any_of(allRocks.begin(), allRocks.end(), [=](const Obstacle& obstacle) {
                return std::hypot(x - obstacle.pos.x, z - obstacle.z) <
                       obstacle.radius + Game3D::PlayerRadius;
            });
        }
    }
    check(allThreatened, "no permanent safe spot across 12245 sampled positions including flight boundaries");
}
}

#include "PointerAimChecks.h"
#include "MeteorChecks.h"
#include "OrbitChecks.h"
#include "BossAttackChecks.h"

// Medir la simulación con entradas normales en lugar de repetir las fórmulas
// de dificultad en las pruebas. Se omiten los sectores anteriores al que se mide.
void checkCombatProgression() {
    auto sector = [](int level) {
        Game3D game;
        game.startRun(1);
        if (level > 1) {
            game.level = level - 1;
            game.phase = Phase::Upgrade;
            game.skipUpgrade();
        }
        return game;
    };
    struct Sample {
        float speed = 0, firstShot = 0, interval = 0, firstDive = 0;
        int shooters = 0, basic = 0, armoured = 0;
    };
    auto observe = [&](int level) {
        auto g = sector(level);
        Sample s;
        for (const auto& enemy : g.enemies) {
            if (enemy.type == 0) {
                s.basic = enemy.hp;
            } else {
                s.armoured = enemy.hp;
            }
        }
        int lastId = -1;
        for (int tick = 0; tick < 8 * 60 && (!s.firstDive || !s.interval); ++tick) {
            g.update({});
            for (const auto& b : g.bullets) {
                if (b.ally || b.id <= lastId) {
                    continue;
                }
                lastId = b.id;
                if (s.firstShot == 0) {
                    s.firstShot = g.stageTime;
                    s.speed = std::hypot(b.velocityX, b.velocityY, b.velocityZ);
                }
                if (s.firstShot == g.stageTime) {
                    ++s.shooters;
                } else if (s.interval == 0) {
                    s.interval = g.stageTime - s.firstShot;
                }
            }
            for (const auto& e : g.enemies) {
                if (!s.firstDive && e.phase == EnemyPhase::Diving) {
                    s.firstDive = g.stageTime;
                }
            }
        }
        return s;
    };
    auto previous = observe(1);
    check(previous.basic == 1 && previous.armoured == 2 && previous.shooters == 1 &&
              std::abs(previous.speed - 8.0f) < 0.01f && std::abs(previous.interval - 2.3f) < 0.03f,
          "normal opening keeps the original hull and firing cadence");
    bool faster = true, tougher = true;
    for (int level : {2, 5, 6, 9, 10, 13}) {
        const auto now = observe(level);
        faster &= now.firstDive > 0 && now.firstDive < previous.firstDive &&
                  now.firstShot < previous.firstShot && now.speed > previous.speed && now.interval > 0 &&
                  now.interval < previous.interval;
        tougher &= now.armoured > previous.armoured && now.basic >= previous.basic &&
                   (level % 4 != 1 || now.basic > previous.basic);
        previous = now;
    }
    check(faster, "successive formations dive earlier, fire sooner and launch faster shots more often");
    check(tougher && previous.shooters == 3,
          "new cycles reinforce the hulls and reach three distinct shooters");
    const auto late = observe(999997);
    check(late.basic <= 11 && late.armoured <= 17 && late.speed <= 15.01f && late.interval >= 0.89f &&
              late.shooters == 3,
          "late formations keep bounded hull, speed and volley rate");

    for (float dt : {1.0f / 30, 1.0f / 60, 1.0f / 120}) {
        float previousPeriod = 100;
        int lastHull = 0;
        bool rising = true;
        for (int level : {4, 8, 12, 16, 20, 24, 28}) {
            auto g = sector(level);
            int lastId = -1, shots = 0;
            float warning = 0;
            while (g.stageTime < 8 && g.bossWave.pattern == BossWavePattern::EquatorialBelt &&
                   g.phase == Phase::Playing) {
                g.update({}, dt);
                if (!warning && g.bossWave.phase == BossWavePhase::Expanding) {
                    warning = g.stageTime;
                }
                for (const auto& b : g.bullets) {
                    if (!b.ally && b.id > lastId) {
                        ++shots;
                        lastId = b.id;
                    }
                }
            }
            rising &= g.bossMaxHealth > lastHull && g.bossMaxHealth <= 360 &&
                      g.bossWave.pattern == BossWavePattern::PolarCaps && g.stageTime < previousPeriod &&
                      std::abs(warning - BossWave::WarningTime) <= dt + 0.001f &&
                      shots == (level == 4 ? 3 : 6);
            previousPeriod = g.stageTime;
            lastHull = g.bossMaxHealth;
        }
        check(rising,
              "each orbital boss speeds up without losing the warning or duplicating a volley across steps");
    }
}

void checkRoguelike() {
    auto clearSector = [](Game3D& game) {
        // Fixture de transicion: las partidas naturales se comprueban al final.
        if (game.stage == Stage::Evasion) {
            game.stageTime = game.stageDuration;
        } else {
            for (auto& enemy : game.enemies) {
                enemy.alive = false;
            }
        }
        game.update({});
    };
    auto hostileHit = [](Game3D& game) {
        game.invulnerable = 0;
        Bullet incoming;
        incoming.id = 99999;
        incoming.ally = false;
        incoming.pos = incoming.previous = game.player;
        incoming.z = incoming.previousZ = game.playerZ;
        game.bullets.push_back(incoming);
        game.update({});
    };

    Game3D game;
    check(game.profile.credits == 120 && game.skinUnlocked(0) && !game.skinUnlocked(1),
          "new profile starts with virtual credits and the original skin");
    game.profile.credits = 777;
    game.profile.unlockedSkins |= 1u << 4;
    game.profile.selectedSkins[2] = 4;
    game.selectedShip = 2;
    game.startRun(1234);
    check(game.rogueMode && game.phase == Phase::Playing && game.level == 1 && game.health == 100 &&
              game.maxHealth == 100 && game.currentSkin() == 4 && game.profile.runs == 1,
          "new expedition keeps cosmetics and initializes run health");
    game.equipment[0] = {ModuleType::Damage, 3};
    game.startRun(1234);
    check(game.modulePower(ModuleType::Damage) == 0 && game.profile.credits == 777 &&
              game.profile.selectedSkins[2] == 4 && game.profile.runs == 2,
          "restart loses run equipment and preserves the durable profile");
    game.returnToMenu();
    check(game.phase == Phase::Menu && game.currentSkin() == 4 && game.profile.credits == 777,
          "return to menu preserves profile data");
    game.profile.selectedSkins[2] = 99;
    check(game.currentSkin() == 0 && !game.skinUnlocked(-1) && !game.skinUnlocked(99),
          "invalid or locked skin selections fall back to the original");
    game.openHangar();
    game.selectShip(1);
    const auto oldRevision = game.profile.revision;
    game.cycleSkin(1);
    check(game.currentSkin() == 4 && game.profile.selectedSkins[1] == 4 &&
              game.profile.revision > oldRevision,
          "hangar selects a ship and cycles only through owned skins");
    game.openSlots();
    check(game.phase == Phase::Slots, "hangar can open the prize machine");
    const int beforeSpin = game.profile.credits;
    game.spinSlots();
    const auto chargedProfile = game.profile;
    check(game.slotSpinning && game.slotTime == 0 && game.profile.spins == 1 &&
              game.profile.credits == beforeSpin - Game3D::SlotCost + game.slotRewardCredits,
          "spin charges once and atomically awards its deterministic prize");
    game.spinSlots();
    game.closePanel();
    check(game.phase == Phase::Slots && game.profile.credits == chargedProfile.credits &&
              game.profile.rngState == chargedProfile.rngState && game.profile.spins == chargedProfile.spins,
          "repeated spin and close commands cannot interrupt or duplicate a prize");
    game.advanceUi(2.19f);
    const bool stillSpinning = game.slotSpinning;
    game.advanceUi(0.02f);
    check(stillSpinning && !game.slotSpinning && game.slotTime == 2.2f &&
              std::all_of(game.reels.begin(), game.reels.end(),
                          [](int value) { return value >= 0 && value < Game3D::SkinCount; }),
          "three reels finish at 2.2 seconds with valid skin symbols");
    game.closePanel();
    check(game.phase == Phase::Hangar, "closing slots returns to the originating hangar");
    game.closePanel();
    game.profile.credits = 59;
    game.openSlots();
    const auto poorProfile = game.profile;
    game.spinSlots();
    check(!game.slotSpinning && game.profile.credits == poorProfile.credits &&
              game.profile.rngState == poorProfile.rngState && game.profile.revision == poorProfile.revision,
          "insufficient credits cause no debit, prize or random-state mutation");
    game.closePanel();

    Game3D guarantee;
    guarantee.profile.credits = 1000;
    guarantee.profile.unlockedSkins = (1u << Game3D::SkinCount) - 1u - (1u << 8);
    guarantee.profile.pity = 2;
    guarantee.openSlots();
    guarantee.spinSlots();
    check(guarantee.slotRewardSkin == 8 && guarantee.skinUnlocked(8) && guarantee.profile.pity == 0,
          "third spin without a new skin guarantees a remaining locked skin");
    const auto atomicProfile = guarantee.profile;
    guarantee.returnToMenu();
    guarantee.advanceUi(20);
    check(guarantee.profile.credits == atomicProfile.credits &&
              guarantee.profile.unlockedSkins == atomicProfile.unlockedSkins,
          "leaving an animation cannot roll back or repeat its atomic reward");
    guarantee.openSlots();
    const int duplicateWallet = guarantee.profile.credits;
    guarantee.spinSlots();
    check(guarantee.slotRewardSkin == -1 && guarantee.slotRewardCredits > 0 &&
              guarantee.profile.credits == duplicateWallet - Game3D::SlotCost + guarantee.slotRewardCredits,
          "a complete skin collection converts prizes into virtual credits");
    bool completedPity = guarantee.profile.pity == 0;
    for (int spin = 0; spin < 4; ++spin) {
        guarantee.advanceUi(3);
        guarantee.spinSlots();
        completedPity &= guarantee.profile.pity == 0;
    }
    check(completedPity, "complete collections keep a persistable zero pity counter across further spins");

    Game3D first, second;
    first.startRun(0x51515);
    second.profile.rngState = 123;
    second.profile.credits = 999;
    second.startRun(0x51515);
    clearSector(first);
    clearSector(second);
    check(first.phase == Phase::Upgrade && first.offers == second.offers,
          "explicit run seeds reproduce upgrade choices independently of the cosmetic profile");
    check(first.offers[0] != ModuleType::None && first.offers[0] != first.offers[1] &&
              first.offers[1] != first.offers[2] && first.offers[0] != first.offers[2],
          "reward offers contain three distinct modules");
    const int wallet = first.profile.credits;
    const auto revision = first.profile.revision;
    const float frozenTime = first.time;
    first.update({true, false, true}, 10);
    first.chooseUpgrade(-1);
    first.chooseUpgrade(3);
    check(first.phase == Phase::Upgrade && first.time == frozenTime && first.profile.credits == wallet &&
              first.profile.revision == revision,
          "reward phase freezes combat and cannot repeat its credit award");
    first.chooseUpgrade(0);
    check(first.phase == Phase::Playing && first.level == 2 && first.modulePower(second.offers[0]) == 1,
          "choosing an upgrade equips it and starts exactly the next level");

    Game3D skipped;
    skipped.startRun(37);
    skipped.equipment = {{{ModuleType::Damage, 5}, {ModuleType::FireRate, 5}, {ModuleType::Armour, 5}}};
    skipped.health = 61;
    skipped.regenDelay = 4;
    clearSector(skipped);
    check(skipped.phase == Phase::Upgrade &&
              std::all_of(skipped.offers.begin(), skipped.offers.end(),
                          [](ModuleType type) { return type == ModuleType::None; }),
          "a fully upgraded ship receives sector credits without being offered an unusable module");
    const auto keptEquipment = skipped.equipment;
    const float keptHealth = skipped.health;
    const int keptCredits = skipped.profile.credits;
    const unsigned keptRevision = skipped.profile.revision;
    skipped.skipUpgrade();
    const bool equipmentKept = std::equal(
        skipped.equipment.begin(), skipped.equipment.end(), keptEquipment.begin(),
        [](const ModuleSlot& a, const ModuleSlot& b) { return a.type == b.type && a.tier == b.tier; });
    check(skipped.level == 2 && skipped.phase == Phase::Playing && equipmentKept &&
              skipped.health == keptHealth && skipped.profile.credits == keptCredits &&
              skipped.profile.revision == keptRevision,
          "skipping an upgrade preserves a finished build and hull without awarding credits twice");
    skipped.skipUpgrade();
    check(skipped.level == 2 && skipped.profile.credits == keptCredits &&
              std::all_of(skipped.offers.begin(), skipped.offers.end(),
                          [](ModuleType type) { return type == ModuleType::None; }),
          "skip consumes its offer once and cannot advance again outside the reward phase");

    Game3D equipment;
    equipment.startRun(7);
    equipment.phase = Phase::Upgrade;
    equipment.offers = {ModuleType::Damage, ModuleType::Hull, ModuleType::Regen};
    equipment.chooseUpgrade(0);
    equipment.phase = Phase::Upgrade;
    equipment.offers[0] = ModuleType::Damage;
    equipment.chooseUpgrade(0);
    check(equipment.equipment[0].type == ModuleType::Damage && equipment.equipment[0].tier == 2 &&
              equipment.equipment[1].type == ModuleType::None,
          "repeated modules upgrade their tier without consuming another slot");
    equipment.phase = Phase::Upgrade;
    equipment.offers[0] = ModuleType::Armour;
    equipment.chooseUpgrade(0);
    check(equipment.equipment[0].type == ModuleType::Damage &&
              equipment.equipment[1].type == ModuleType::Armour && equipment.equipment[1].tier == 1 &&
              equipment.equipment[2].type == ModuleType::None,
          "the shield installs in the first free slot and the first module keeps its place");
    equipment.phase = Phase::Upgrade;
    equipment.offers[0] = ModuleType::Engine;
    equipment.chooseUpgrade(0);
    clearSector(equipment);
    check(std::count(equipment.offers.begin(), equipment.offers.end(), ModuleType::Damage) == 1 &&
              std::count(equipment.offers.begin(), equipment.offers.end(), ModuleType::Armour) == 1 &&
              std::count(equipment.offers.begin(), equipment.offers.end(), ModuleType::Engine) == 1,
          "a full ship can roll only its three installed modules, with no duplicate cards");
    equipment.equipment = {{{ModuleType::Damage, 5}, {ModuleType::FireRate, 2}, {ModuleType::Armour, 1}}};
    equipment.skipUpgrade();
    clearSector(equipment);
    check(std::count(equipment.offers.begin(), equipment.offers.end(), ModuleType::FireRate) == 1 &&
              std::count(equipment.offers.begin(), equipment.offers.end(), ModuleType::Armour) == 1 &&
              equipment.offers[2] == ModuleType::None,
          "two eligible modules produce two real choices with the last card left empty");
    equipment.offers[0] = ModuleType::Damage;
    const int atCapLevel = equipment.level;
    equipment.chooseUpgrade(0);
    check(equipment.phase == Phase::Upgrade && equipment.level == atCapLevel &&
              equipment.equipment[0].tier == 5,
          "module cap rejects a wasted upgrade without advancing the sector");
    equipment.offers[0] = ModuleType::Engine;
    equipment.chooseUpgrade(0);
    check(equipment.phase == Phase::Upgrade && equipment.level == atCapLevel &&
              equipment.equipment[2].type == ModuleType::Armour &&
              equipment.equipment[0].type == ModuleType::Damage,
          "a stale offer cannot displace an installed shield or advance the sector");
    equipment.equipment[1].tier = Game3D::MaxModuleTier;
    equipment.skipUpgrade();
    clearSector(equipment);
    check(equipment.offers ==
              std::array<ModuleType, 3>{ModuleType::Armour, ModuleType::None, ModuleType::None},
          "the last module below its cap is the only offer");
    equipment.chooseUpgrade(2);
    check(equipment.phase == Phase::Upgrade, "an empty card does not claim the sector reward");
    equipment.chooseUpgrade(0);
    check(equipment.equipment[2].type == ModuleType::Armour && equipment.equipment[2].tier == 2,
          "the last available upgrade levels the shield in its original slot");

    Game3D hull;
    hull.startRun(2);
    hull.health = 50;
    hull.phase = Phase::Upgrade;
    hull.offers[0] = ModuleType::Hull;
    hull.chooseUpgrade(0);
    check(hull.maxHealth == 125 && hull.health == 75,
          "hull module adds maximum health and its matching repair once");
    hull.phase = Phase::Upgrade;
    hull.offers[0] = ModuleType::Regen;
    hull.chooseUpgrade(0);
    check(std::abs(hull.regenRate - 3.1f) < 0.001f && hull.maxHealth == 125,
          "module stats are derived rather than repeatedly multiplied");
    hull.equipment = {{{ModuleType::Hull, 1}, {ModuleType::Damage, 1}, {ModuleType::FireRate, 1}}};
    hull.health = 20;
    hull.phase = Phase::Upgrade;
    hull.offers[0] = ModuleType::Engine;
    hull.chooseUpgrade(0);
    check(hull.equipment[0].type == ModuleType::Hull && hull.maxHealth == 125 && hull.health == 20,
          "a rejected replacement preserves maximum and current hull");

    Game3D health;
    health.startRun(4);
    hostileHit(health);
    check(health.health == 75 && health.regenDelay == 5 && health.respawn == 0 && health.lives == 3,
          "roguelike hostile shots damage hull instead of consuming legacy lives");
    ticks(health, 240);
    const bool delayHolds = health.health == 75;
    ticks(health, 66);
    check(delayHolds && health.health > 75 && health.health < 75.3f,
          "health regeneration waits five seconds and then heals at two HP per second");
    health.pause();
    const float pausedHealth = health.health, pausedDelay = health.regenDelay;
    health.advanceUi(10);
    ticks(health, 600);
    check(health.health == pausedHealth && health.regenDelay == pausedDelay,
          "pause and UI animation do not advance hull regeneration");
    health.returnToMenu();
    health.health = 40;
    health.advanceUi(10);
    health.update({}, 10);
    check(health.health == 40, "menu never regenerates a run hull");

    Game3D armour;
    armour.startRun(5);
    armour.equipment[0] = {ModuleType::Armour, 3};
    hostileHit(armour);
    check(armour.health > 75 && armour.health < 100, "armour reduces damage but never grants immunity");
    Game3D fatal;
    fatal.startRun(5);
    fatal.health = 5;
    hostileHit(fatal);
    fatal.advanceUi(20);
    ticks(fatal, 1200);
    check(fatal.phase == Phase::Defeat && fatal.health == 0 && fatal.bullets.empty(),
          "zero hull ends the run and cannot be revived by regeneration");

    Game3D difficulty;
    difficulty.startRun(99);
    bool bounded = true;
    for (int sector = 0; sector < 1000; ++sector) {
        const int expected = sector % 4;
        bounded &= difficulty.level == sector + 1 && difficulty.stage == (expected == 2   ? Stage::Evasion
                                                                          : expected == 3 ? Stage::Boss
                                                                                          : Stage::Combat);
        bounded &= difficulty.enemies.size() <= 36 && difficulty.bossMaxHealth <= 360;
        for (const auto& enemy : difficulty.enemies) {
            bounded &= std::abs(enemy.slot.x) <= Game3D::PlayerLimitX && enemy.slotZ >= Game3D::PlayerMinZ &&
                       enemy.slotZ <= Game3D::PlayerMaxZ;
        }
        clearSector(difficulty);
        bounded &= difficulty.phase == Phase::Upgrade;
        if (difficulty.offers[0] == ModuleType::None) {
            difficulty.skipUpgrade();
        } else {
            difficulty.chooseUpgrade(0);
        }
    }
    check(bounded && difficulty.profile.bestLevel == 1000,
          "one thousand incremental sectors keep the repeating stage structure and reachable bounded "
          "formations");

    Game3D normal, hard;
    hard.selectDifficulty(Difficulty::Hard);
    normal.startRun(318);
    hard.startRun(318);
    check(normal.threatCycle() == 1 && normal.remaining() == 36 && hard.threatCycle() == 2 &&
              hard.remaining() == 44 && hard.level == 1,
          "normal and hard start at their own threat level and hard adds eight ships to the opening prism");
    hard.selectDifficulty(Difficulty::Normal);
    hard.pause();
    hard.selectDifficulty(Difficulty::Normal);
    hard.pause();
    check(hard.profile.difficulty == Difficulty::Hard && hard.threatCycle() == 2,
          "pressure is fixed during flight and pause");
    ticks(normal, 230);
    ticks(hard, 230);
    check(normal.bullets.size() == 1 && hard.bullets.size() == 2 &&
              std::abs(hard.bullets[0].pos.x - hard.bullets[1].pos.x) > 1.0f,
          "the opening hard volley comes from two distinct ships");
    // Con una sola nave en pie, la segunda posición de la salva debe quedar vacía.
    hard.startRun(318);
    for (std::size_t i = 1; i < hard.enemies.size(); ++i) {
        hard.enemies[i].alive = false;
    }
    ticks(hard, 230);
    check(hard.bullets.size() == 1, "last hard-mode opponent fires only once per volley");
    for (int sector = 1; sector < 4; ++sector) {
        clearSector(normal);
        clearSector(hard);
        normal.skipUpgrade();
        hard.skipUpgrade();
        if (sector == 2) {
            check(normal.stage == Stage::Evasion && hard.stage == Stage::Evasion &&
                      normal.stageDuration == 10.0f && hard.stageDuration == 11.5f,
                  "both modes reach the cockpit on sector three with different survival times");
        }
    }
    check(normal.bossMaxHealth == 64 && hard.bossMaxHealth == 120 && hard.stage == Stage::Boss,
          "first orbital boss has 64 hull on normal and 120 on hard");
    clearSector(hard);
    hard.skipUpgrade();
    check(hard.level == 5 && hard.threatCycle() == 3 && hard.remaining() == 36,
          "completing the hard boss raises pressure again and starts a new formation");
    hard.startRun(850);
    check(hard.level == 1 && hard.threatCycle() == 2 && hard.remaining() == 44,
          "retry keeps the chosen difficulty and resets sector progression");
    hard.returnToMenu();
    hard.selectDifficulty(Difficulty::Normal);
    hard.startRun(850);
    check(hard.threatCycle() == 1 && hard.remaining() == 36,
          "changing back to normal at the menu restores the original opening wave");

    for (const Difficulty mode : {Difficulty::Normal, Difficulty::Hard}) {
        Game3D natural;
        natural.selectDifficulty(mode);
        natural.startRun(0xC0FFEE);
        natural.selectWeapon(2);
        bool reachedBoss = false, reachedEvasion = false;
        for (int tick = 0; tick < 60 * 600 && natural.phase != Phase::Defeat && natural.level <= 12; ++tick) {
            reachedBoss |= natural.stage == Stage::Boss;
            reachedEvasion |= natural.stage == Stage::Evasion;
            if (natural.phase == Phase::Upgrade) {
                int choice = 0;
                for (int i = 0; i < 3; ++i) {
                    if (natural.offers[i] == ModuleType::Damage) {
                        choice = i;
                    }
                }
                natural.chooseUpgrade(choice);
                natural.selectWeapon(natural.stage == Stage::Boss ? 1 : 2);
            } else {
                natural.update(pilot(natural));
            }
        }
        std::cout << "ROGUE PILOT " << (mode == Difficulty::Hard ? "hard" : "normal")
                  << " level=" << natural.level << " health=" << natural.health
                  << " credits=" << natural.profile.credits << '\n';
        check(natural.level == 13 && natural.health > 0 && reachedBoss && reachedEvasion,
              mode == Difficulty::Hard
                  ? "hard pilot clears three complete cycles with ordinary flight and aim"
                  : "normal pilot clears three complete cycles with ordinary flight and aim");
    }
    Game3D idle;
    idle.startRun(42);
    ticks(idle, 60 * 90);
    check(idle.phase == Phase::Defeat && idle.health == 0,
          "an idle expedition naturally loses all hull despite delayed regeneration");
}

int main() {
    try {
        checkPointerAim();
        checkOffscreenContacts();
        checkEnemyAim(check);
        runEnemyFlightChecks(check);
        checkMeteorWalls();
        checkBlockOrbit();
        checkBossOrbit();
        checkFlightDynamics();
        checkBossAttacks();
        checkCombatProgression();
        Game3D game;
        game.reset();
        check(game.wave == 1 && game.stage == Stage::Combat && game.remaining() == 16 && game.lives == 3,
              "fresh campaign starts with sixteen enemies and three lives");
        ticks(game, 30, {false, true, false});
        check(std::abs(game.player.x - 2.25f) < 0.001f && game.flightVelocity.x == 6.0f,
              "lateral thrust ramps to six units per second");
        game.reset();
        ticks(game, 30, {false, false, false, true});
        check(std::abs(game.playerZ - 3.0f) < 0.001f && game.player.y == -4,
              "vertical control changes world Z");
        game.reset();
        ticks(game, 30, {false, true, false, true});
        check(std::abs(std::hypot(game.flightVelocity.x, game.playerZ / 0.5f) - 6.0f) < 0.001f,
              "diagonal commanded speed is normalized");
        ticks(game, 120, {false, true, false, true});
        check(game.player.x == Game3D::PlayerLimitX && game.playerZ == Game3D::PlayerMaxZ,
              "upper right movement limits");
        ticks(game, 240, {true, false, false, false, true});
        check(game.player.x == -Game3D::PlayerLimitX && game.playerZ == Game3D::PlayerMinZ,
              "lower left movement limits");
        game.reset();
        ticks(game, 60, {true, true, false, true, true});
        check(game.player.x == 0 && game.playerZ == 0, "opposite controls cancel on both axes");

        game.reset();
        // El picado pasa por la posición del piloto. Apartamos su colisión
        // para observar el regreso de las mismas naves durante los 28 segundos.
        game.respawn = 30.0f;
        bool seen[5]{};
        float maximumStep = 0, minimumZ = 100, maximumZ = -100;
        for (int tick = 0; tick < 60 * 28; ++tick) {
            game.update({});
            for (const auto& enemy : game.enemies) {
                if (!enemy.alive || enemy.timer < 0) {
                    continue;
                }
                seen[static_cast<int>(enemy.phase)] = true;
                const float dx = enemy.pos.x - enemy.previous.x;
                const float dy = enemy.pos.y - enemy.previous.y;
                const float dz = enemy.z - enemy.previousZ;
                maximumStep = std::max(maximumStep, std::sqrt(dx * dx + dy * dy + dz * dz));
                minimumZ = std::min(minimumZ, enemy.z);
                maximumZ = std::max(maximumZ, enemy.z);
            }
        }
        check(std::all_of(std::begin(seen), std::end(seen), [](bool value) { return value; }),
              "enemies enter form warn dive and return");
        check(maximumStep < 0.9f && maximumZ - minimumZ > 5.0f, "enemy paths remain continuous in XYZ");

        game = fixture();
        game.playerZ = 2.0f;
        game.update({false, false, true});
        check(game.bullets.front().velocityX == 0 && game.bullets.front().velocityZ == 0 &&
                  game.bullets.front().z == 2.0f,
              "normal shots follow the player's actual height");
        ticks(game, 30);
        check(game.kills == 0, "aligned X at the wrong height does not kill");
        game = fixture();
        ticks(game, 35, {false, false, true});
        check(game.kills == 1 && game.stage == Stage::Evasion,
              "manual XYZ alignment hits and advances the stage");
        game = fixture();
        game.bullets = {{9000, true, true, {0.84f, 7}, {0.84f, 7}}};
        game.update({});
        check(game.kills == 1, "shots touching the visible wing width register a hit");
        game = fixture();
        game.bullets = {{9000, true, true, {1.05f, 7}, {1.05f, 7}}};
        game.update({});
        check(game.kills == 0, "shots visibly beyond the wing collider remain misses");
        check(Game3D::hitTime3D({0, -2}, {0, 2}, 2, 2, {0, 0}, {0, 0}, 0, 0, 0.46f) < 0,
              "projected overlap alone is not collision");
        check(Game3D::hitTime3D({0, 0}, {0, 0}, -2, 2, {0, 0}, {0, 0}, 0, 0, 0.46f) >= 0,
              "fast vertical paths use swept contact");
        // El disparo caduca a mitad del paso. El destello debe quedar en el
        // primer contacto, no en el extremo de la trayectoria recortada.
        game.startRun(1);
        game.enemies.resize(1);
        auto& target = game.enemies.front();
        target.phase = EnemyPhase::Formation;
        target.timer = 0;
        target.slot = target.pos = target.previous = {0, 7};
        target.slotZ = target.z = target.previousZ = 0;
        target.hp = 2;
        Bullet shortShot;
        shortShot.pos = {0, 7};
        shortShot.z = -1.0f;
        shortShot.velocityZ = Game3D::PlayerShotSpeed;
        shortShot.ttl = Game3D::Step * 0.5f;
        game.bullets = {shortShot};
        game.update({});
        check(game.sparks.size() == 1 &&
                  std::abs(game.sparks.front().z + target.radius + shortShot.radius) < 0.0001f,
              "impact sparks use the swept hit position even if a projectile expires during the step");

        game = fixture();
        game.selectWeapon(1);
        game.update({false, false, true});
        check(game.bullets.size() == 2 &&
                  std::abs(game.bullets[1].pos.x - game.bullets[0].pos.x - 0.56f) < 0.001f,
              "double shot uses two separate parallel barrels");
        check(game.bullets[0].velocityX == 0 && game.bullets[1].velocityX == 0,
              "parallel shots do not converge artificially");
        game = fixture();
        game.selectWeapon(2);
        game.update({false, false, true});
        check(game.bullets.size() == 3 && game.bullets[0].velocityX < 0 && game.bullets[1].velocityX == 0 &&
                  game.bullets[2].velocityX > 0,
              "triple shot produces a spatial fan");
        for (const auto& bullet : game.bullets) {
            const float speed =
                std::sqrt(bullet.velocityX * bullet.velocityX + bullet.velocityY * bullet.velocityY);
            check(std::abs(speed - Game3D::PlayerShotSpeed) < 0.001f,
                  "fan projectiles have constant resultant speed");
        }
        game = fixture();
        game.player.x = 0.8f;
        game.selectWeapon(3);
        game.update({false, false, true});
        const auto missile = game.bullets.front();
        check(missile.kind == 3 && missile.damage == 4 && missile.velocityX < 0,
              "missile fixes a three-dimensional launch direction");
        game.player.x = -5;
        game.update({});
        check(game.bullets.front().velocityX == missile.velocityX,
              "missile trajectory stays fixed after launch");
        game = fixture();
        game.update({false, false, false, false, false, true});
        check(game.shots == 1 && game.specialCooldown == 4.0f, "special missile starts its cooldown");
        ticks(game, 60, {false, false, false, false, false, true});
        check(game.shots == 1, "held special cannot bypass cooldown");

        game = fixture();
        game.bullets = {{100, true, true, {0, 6.9f}, {0, 6.9f}}, {101, true, true, {0, 6.9f}, {0, 6.9f}}};
        game.update({});
        check(game.kills == 1 && game.score == 100, "simultaneous lethal shots award one kill");
        game = fixture();
        game.enemies.resize(6, game.enemies.front());
        for (int index = 0; index < 6; ++index) {
            game.enemies[index].id = index;
        }
        const std::vector<Bullet> volley{{1000, true, true, {0, 7}, {0, 7}},
                                         {1001, true, true, {0, 7}, {0, 7}},
                                         {1002, true, true, {0, 7}, {0, 7}}};
        game.bullets = volley;
        game.update({});
        check(game.hitStreak == 3 && game.multiplier == 2 && game.score == 400,
              "third consecutive kill applies double points");
        game.bullets = volley;
        game.update({});
        check(game.hitStreak == 6 && game.multiplier == 3 && game.score == 1100,
              "sixth consecutive kill applies triple points once");
        game.bullets = {{1003, true, true, {0, 54}, {0, 54}, 0.001f}};
        game.update({});
        check(game.hitStreak == 0 && game.multiplier == 1 && game.score == 1100,
              "a missed shot resets the combo without removing earned points");

        // Reproduce a successful spread shot whose unused pellets leave the scene.
        for (int weapon : {1, 2}) {
            game = fixture();
            game.enemies.front().slot.y = game.enemies.front().pos.y = game.enemies.front().previous.y =
                18.0f;
            Enemy distant = game.enemies.front();
            distant.id = 1;
            distant.slot = distant.pos = distant.previous = {6, 30};
            distant.slotZ = distant.z = distant.previousZ = 4;
            game.enemies.push_back(distant);
            game.hitStreak = 2;
            game.selectWeapon(weapon);
            game.update({false, false, true});
            ticks(game, 115);
            check(game.kills == 1 && game.hitStreak == 3 && game.multiplier == 2,
                  "a successful double or triple salvo keeps its combo after the other pellets miss");
            game.playerZ = game.previousPlayerZ = -3;
            game.update({false, false, true});
            ticks(game, 115);
            check(game.hitStreak == 0 && game.multiplier == 1,
                  "an entirely missed later salvo still resets the combo");
        }
        game = fixture();
        game.bullets = {{100, true, true, {0, 7}, {0, 7}, 0}};
        game.update({});
        check(game.kills == 0, "expired projectiles cannot hit");
        game = fixture();
        game.enemies.front().hp = game.enemies.front().maxHp = 2;
        game.update({false, false, true});
        ticks(game, 25);
        check(game.hits == 1 && game.kills == 0 && game.enemies.front().hp == 1,
              "a nonlethal armored hit is reported to audio independently of kills");
        game.reset();
        game.invulnerable = 0;
        Bullet expiring;
        expiring.id = 9000;
        expiring.ally = false;
        expiring.pos = expiring.previous = {0.59f, -4};
        expiring.radius = 0.17f;
        expiring.ttl = 0.001f;
        game.bullets = {expiring};
        game.update({false, true});
        check(game.lives == 3, "a projectile cannot collide with movement after its expiry inside a step");
        game.reset();
        game.invulnerable = 0;
        game.bullets = {{100, false, true, game.player, game.player},
                        {101, false, true, game.player, game.player}};
        game.update({});
        check(game.lives == 2 && game.respawn > 0, "simultaneous hostile hits cost one life");
        check(game.damageFlash > 0, "damage starts visible feedback even in cockpit view");
        game.pause();
        const float pausedFlash = game.damageFlash;
        ticks(game, 30);
        check(game.damageFlash == pausedFlash, "pause freezes damage feedback with gameplay");
        game.pause();
        ticks(game, 45);
        check(game.player.x == 0 && game.playerZ == 0 && game.invulnerable > 0,
              "respawn resets both axes with protection");
        check(game.damageFlash == 0, "damage flash clears before protected flight resumes");

        game.reset();
        for (auto& enemy : game.enemies) {
            enemy.alive = false;
        }
        game.update({});
        check(game.stage == Stage::Evasion && game.stageDuration == 12.0f,
              "first combat leads to a timed cockpit evasion");
        checkEvasion(game);
        Game3D camper = game;
        camper.player.x = Game3D::PlayerLimitX;
        camper.previousPlayer = camper.player;
        while (camper.stage == Stage::Evasion && camper.phase == Phase::Playing) {
            camper.update({});
        }
        check(camper.lives < 3, "remaining still at the right boundary no longer bypasses evasion");
        ticks(game, 65);
        int clearCells = 0;
        if (!game.obstacles.empty()) {
            openingAt(game, game.obstacles.front().pos.y, &clearCells);
        }
        check(clearCells == 1, "asteroid wall leaves one clear three-dimensional opening");
        const float obstacleY = game.obstacles.front().pos.y;
        game.update({});
        check(game.obstacles.front().pos.y < obstacleY &&
                  game.obstacles.front().z == game.obstacles.front().previousZ,
              "obstacles approach along real world depth");
        const float time = game.time, stageTime = game.stageTime;
        const auto obstacles = game.obstacles;
        game.pause();
        ticks(game, 120, {false, true, true, true});
        check(game.time == time && game.stageTime == stageTime &&
                  game.obstacles.front().pos.y == obstacles.front().pos.y,
              "pause freezes stage camera clock and hazards");
        game.pause();
        game.invulnerable = 999;
        while (game.stage == Stage::Evasion) {
            game.update(pilot(game));
        }
        check(game.wave == 2 && game.remaining() == 25 && game.obstacles.empty(),
              "second wave starts with clean transient state");
        for (auto& enemy : game.enemies) {
            enemy.alive = false;
        }
        game.update({});
        check(game.stage == Stage::Evasion && game.stageDuration == 15.0f,
              "second evasion is a distinct timed phase");
        checkEvasion(game);
        while (game.stage == Stage::Evasion) {
            game.update(pilot(game));
        }
        check(game.wave == 3 && game.remaining() == 25, "third wave fills a five by five matrix");
        for (auto& enemy : game.enemies) {
            enemy.alive = false;
        }
        game.update({});
        check(game.stage == Stage::Boss && game.bossHealth == 36 && game.remaining() == 1,
              "clearing three waves introduces the boss");
        Game3D acceleratingBoss = game;
        ticks(acceleratingBoss, 240);
        acceleratingBoss.bossHealth = acceleratingBoss.enemies.front().hp =
            acceleratingBoss.bossMaxHealth / 2;
        acceleratingBoss.update({});
        const Enemy& movingBoss = acceleratingBoss.enemies.front();
        const float bossDx = movingBoss.pos.x - movingBoss.previous.x;
        const float bossDy = movingBoss.pos.y - movingBoss.previous.y;
        const float bossDz = movingBoss.z - movingBoss.previousZ;
        check(std::sqrt(bossDx * bossDx + bossDy * bossDy + bossDz * bossDz) < 0.1f,
              "boss accelerates below half health without teleporting");
        auto& boss = game.enemies.front();
        boss.phase = EnemyPhase::Formation;
        boss.timer = 0;
        boss.pos = boss.previous = {0, 24};
        boss.z = boss.previousZ = 1.1f;
        Game3D aboveBoss = game;
        Bullet highShot;
        highShot.id = 8998;
        highShot.pos = highShot.previous = {0, 21};
        highShot.z = highShot.previousZ = boss.z + 2.5f;
        aboveBoss.bullets = {highShot};
        ticks(aboveBoss, 20);
        check(aboveBoss.bossHealth == aboveBoss.bossMaxHealth,
              "a shot 2.5 units above the boss passes without hitting empty space");
        Game3D wingBoss = game;
        Bullet wingShot;
        wingShot.id = 8999;
        wingShot.pos = wingShot.previous = {2.9f, 22};
        wingShot.z = wingShot.previousZ = boss.z;
        wingBoss.bullets = {wingShot};
        ticks(wingBoss, 12);
        check(wingBoss.bossHealth == wingBoss.bossMaxHealth - 1,
              "the boss ellipsoid still includes shots near the outer wing");
        Bullet shot;
        shot.id = 9000;
        shot.pos = shot.previous = {0, 24};
        shot.z = shot.previousZ = 1.1f;
        shot.damage = 4;
        game.bullets = {shot};
        game.update({});
        check(game.bossHealth == 32 && game.kills == 0 && game.enemies.front().hitFlash > 0,
              "boss takes damage over multiple hits with feedback");
        game.enemies.front().hp = game.bossHealth = 1;
        game.lives = 1;
        game.invulnerable = game.respawn = 0;
        shot.pos = shot.previous = game.enemies.front().pos;
        shot.z = shot.previousZ = game.enemies.front().z;
        Bullet hostile;
        hostile.id = 9001;
        hostile.ally = false;
        hostile.pos = hostile.previous = game.player;
        hostile.z = hostile.previousZ = game.playerZ;
        game.bullets = {shot, hostile};
        game.update({});
        check(game.phase == Phase::Defeat && game.bossHealth == 0,
              "defeat takes priority over the simultaneous final boss kill");

        game.reset();
        game.selectedShip = 2;
        game.selectWeapon(2);
        game.score = 400;
        game.reset();
        check(game.selectedShip == 2 && game.weapon == Weapon::Triple && game.bestScore >= 400 &&
                  game.score == 0,
              "restart preserves ship weapon and record");
        game.returnToMenu();
        game.selectShip(1);
        check(game.phase == Phase::Menu && game.selectedShip == 1 && game.obstacles.empty(),
              "menu returns to a clean selection state");

        game.reset();
        game.selectWeapon(2);
        float minHeight = game.playerZ, maxHeight = game.playerZ;
        bool stages[3]{};
        for (int tick = 0; tick < 60 * 300 && game.phase == Phase::Playing; ++tick) {
            stages[static_cast<int>(game.stage)] = true;
            if (game.stage == Stage::Boss) {
                game.selectWeapon(1);
            }
            game.update(pilot(game));
            minHeight = std::min(minHeight, game.playerZ);
            maxHeight = std::max(maxHeight, game.playerZ);
        }
        std::cout << "PILOT lives=" << game.lives << " kills=" << game.kills << " wave=" << game.wave
                  << " stage=" << static_cast<int>(game.stage) << " seconds=" << game.time << '\n';
        check(game.phase == Phase::Victory && game.bossHealth == 0 && game.wave == 3,
              "pilot completes the entire campaign through ordinary inputs");
        check(stages[0] && stages[1] && stages[2] && maxHeight - minHeight > 5.0f,
              "campaign exercises combat evasion boss and vertical control");
        game.reset();
        ticks(game, 60 * 90);
        check(game.phase == Phase::Defeat && game.lives == 0, "idle player loses naturally");
        checkRoguelike();
        std::cout << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
