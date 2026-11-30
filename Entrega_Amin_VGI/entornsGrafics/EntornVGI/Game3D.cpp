#include "Game3D.h"
#include <algorithm>
#include <cmath>

namespace galaga {
namespace {
struct Point3 { float x, y, z; };

std::uint32_t randomNext(std::uint32_t& state) {
    if (!state) state = 0xA17E5u;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int difficultyCycle(const Game3D& game) {
    // Cada jefe cierra cuatro sectores. En difícil la formación inicial ya tiene
    // la presión del segundo ciclo, aunque la incursión siga empezando en el sector 1.
    const int completedCycles = (std::max(game.level, 1) - 1) / 4;
    return std::min(completedCycles + (game.profile.difficulty == Difficulty::Hard ? 1 : 0), 20);
}

Point3 formationPosition(const Enemy& enemy, float time) {
    return {enemy.slot.x + std::sin(time * .7f + enemy.id) * .25f,
            enemy.slot.y + std::sin(time * .5f + enemy.id) * .6f,
            enemy.slotZ + std::sin(time * .7f + enemy.id * .3f) * .2f};
}

Point3 bezier(Point3 start, Point3 first, Point3 second, Point3 end, float t) {
    t = std::clamp(t, 0.f, 1.f);
    const float s = 1.f - t;
    const float a = s * s * s, b = 3.f * s * s * t;
    const float c = 3.f * s * t * t, d = t * t * t;
    return {a * start.x + b * first.x + c * second.x + d * end.x,
            a * start.y + b * first.y + c * second.y + d * end.y,
            a * start.z + b * first.z + c * second.z + d * end.z};
}

void place(Enemy& enemy, Point3 point) {
    enemy.pos = {point.x, point.y};
    enemy.z = point.z;
}

void beginPath(Enemy& enemy, EnemyPhase phase) {
    enemy.phase = phase;
    enemy.timer = 0;
    enemy.start = enemy.pos;
    enemy.startZ = enemy.z;
    enemy.shot = false;
}

float weaponCadence(Weapon weapon) {
    switch (weapon) {
    case Weapon::Double: return .24f;
    case Weapon::Triple: return .32f;
    case Weapon::Missile: return .85f;
    default: return .18f;
    }
}

bool retired(const Bullet& bullet) {
    return !bullet.alive || bullet.ttl <= 0 || bullet.pos.y > 55.f || bullet.pos.y < -5.3f ||
        std::abs(bullet.pos.x) > 18.f || bullet.z < -12.f || bullet.z > 14.f;
}

float enemyHitTime(Vec2 start, Vec2 end, float startZ, float endZ,
    const Enemy& enemy, Vec2 enemyEnd, float enemyEndZ, float otherRadius) {
    if (enemy.type != 2) {
        return Game3D::hitTime3D(start, end, startZ, endZ,
            enemy.previous, enemyEnd, enemy.previousZ, enemyEndZ, enemy.radius + otherRadius);
    }

    // Scale relative movement into a unit sphere. Expanding each semiaxis
    // includes the projectile/player radius without giving the wide wings
    // an equally tall, invisible collision volume.
    const Point3 axes{Game3D::BossHitRadius + otherRadius,
        Game3D::BossHitDepth + otherRadius, Game3D::BossHitHeight + otherRadius};
    const Vec2 relativeStart{(start.x - enemy.previous.x) / axes.x,
        (start.y - enemy.previous.y) / axes.y};
    const Vec2 relativeEnd{(end.x - enemyEnd.x) / axes.x,
        (end.y - enemyEnd.y) / axes.y};
    const float relativeStartZ = (startZ - enemy.previousZ) / axes.z;
    const float relativeEndZ = (endZ - enemyEndZ) / axes.z;
    return Game3D::hitTime3D(relativeStart, relativeEnd, relativeStartZ, relativeEndZ,
        {}, {}, 0, 0, 1.f);
}
}

float Bullet::forwardSpeed() const {
    return velocityY != 0 ? velocityY : (ally ? Game3D::PlayerShotSpeed : -Game3D::EnemyShotSpeed);
}

const char* Game3D::skinName(int index) {
    static const char* names[]{"ORIGINAL", "ION CIAN", u8"CARMESÍ", "JADE", "AMATISTA",
        "SOLAR", "GLACIAR", "OBSIDIANA", "SUPERNOVA"};
    return names[std::clamp(index, 0, SkinCount - 1)];
}

const char* Game3D::moduleName(ModuleType type) {
    static const char* names[]{u8"VACÍO", "POTENCIA", "CADENCIA", u8"REGENERACIÓN", "CASCO",
        "ESCUDO", "MOTOR", "MISILES"};
    return names[std::clamp(int(type), 0, 7)];
}

const char* Game3D::moduleDescription(ModuleType type) {
    static const char* descriptions[]{"RANURA DISPONIBLE", u8"+1 DE DAÑO POR PROYECTIL",
        "+16% DE LA CADENCIA BASE", "+1,1 DE VIDA/S TRAS 5 S SIN IMPACTOS", u8"+25 DE VIDA MÁXIMA Y ACTUAL",
        u8"BLOQUEA UN 9% DEL DAÑO POR NIVEL", "+8% DE LA VELOCIDAD BASE",
        u8"+2 DE DAÑO POR MISIL. EL ESPECIAL RECARGA ANTES."};
    return descriptions[std::clamp(int(type), 0, 7)];
}

bool Game3D::skinUnlocked(int index) const {
    return index >= 0 && index < SkinCount && (index == 0 || (profile.unlockedSkins & (1u << index)) != 0);
}

int Game3D::currentSkin() const {
    const int selected = profile.selectedSkins[std::clamp(selectedShip, 0, 2)];
    return skinUnlocked(selected) ? selected : 0;
}

int Game3D::modulePower(ModuleType type) const {
    if (type == ModuleType::None || int(type) < 0 || int(type) > 7) return 0;
    int power = 0;
    for (const auto& slot : equipment)
        if (slot.type == type) power += std::clamp(slot.tier, 0, MaxModuleTier);
    return std::min(power, 15);
}

int Game3D::moduleDestination(ModuleType type) const {
    if (type <= ModuleType::None || type > ModuleType::Missile) return -1;
    int firstFree = -1;
    for (int i = 0; i < static_cast<int>(equipment.size()); ++i) {
        const auto& slot = equipment[i];
        // La copia de un módulo siempre mejora el instalado, incluso si queda sitio libre.
        if (slot.type == type) return slot.tier < MaxModuleTier ? i : -1;
        if (firstFree == -1 && slot.type == ModuleType::None) firstFree = i;
    }
    return firstFree;
}

void Game3D::updateEquipment() {
    const float oldMaximum = maxHealth;
    maxHealth = 100.f + 25.f * modulePower(ModuleType::Hull);
    health = std::clamp(health + std::max(0.f, maxHealth - oldMaximum), 0.f, maxHealth);
    regenRate = 2.f + 1.1f * modulePower(ModuleType::Regen);
}

int Game3D::threatCycle() const {
    return difficultyCycle(*this) + 1;
}

void Game3D::selectDifficulty(Difficulty mode) {
    if (phase != Phase::Menu && phase != Phase::ShipSelect && phase != Phase::Hangar) return;
    if (mode == profile.difficulty || (mode != Difficulty::Normal && mode != Difficulty::Hard)) return;
    profile.difficulty = mode;
    ++profile.revision;
}

void Game3D::startRun(std::uint32_t seed) {
    reset();
    rogueMode = true;
    runSeed = seed ? seed : 0xA17E5u;
    runRng = runSeed;
    weapon = Weapon::Single;
    profile.runs = std::clamp(profile.runs, 0, 999999) + 1;
    ++profile.revision;
    statusMessage = u8"NUEVA INCURSIÓN - NIVEL 1";
    startSector();
}

void Game3D::startSector() {
    phase = Phase::Playing;
    const int position = (std::max(1, level) - 1) % 4;
    wave = position == 0 ? 1 : position == 1 ? 2 : position == 2 ? 2 : 3;
    invulnerable = std::max(invulnerable, 1.5f);
    respawn = 0;
    player = previousPlayer = {0, -4};
    playerZ = previousPlayerZ = 0;
    sparks.clear();
    if (position == 2) startEvasion();
    else if (position == 3) startBoss();
    else startWave();
}

void Game3D::finishSector() {
    if (!rogueMode || phase != Phase::Playing) return;
    lastRewardCredits = 75 + std::min(level, 50) * 5 + (stage == Stage::Boss ? 100 : stage == Stage::Evasion ? 15 : 0);
    profile.credits = std::min(1000000, std::clamp(profile.credits, 0, 1000000) + lastRewardCredits);
    profile.bestLevel = std::max(profile.bestLevel, level);
    ++profile.revision;
    std::vector<ModuleType> available;
    for (int value = int(ModuleType::Damage); value <= int(ModuleType::Missile); ++value) {
        const auto type = static_cast<ModuleType>(value);
        if (moduleDestination(type) >= 0) available.push_back(type);
    }
    // Con el equipo completo pueden quedar solo una o dos mejoras. Tomarlas sin
    // reposición evita repetir cartas y los huecos vacíos se ocultan en la vista.
    offers.fill(ModuleType::None);
    for (std::size_t i = 0; i < std::min(offers.size(), available.size()); ++i) {
        const std::size_t pick = i + randomNext(runRng) % (available.size() - i);
        std::swap(available[i], available[pick]);
        offers[i] = available[i];
    }
    phase = Phase::Upgrade;
    bullets.clear();
    obstacles.clear();
    statusMessage = available.empty() ? u8"EQUIPO AL MÁXIMO" : "ELIGE UNA MEJORA";
}

void Game3D::chooseUpgrade(int index) {
    if (phase != Phase::Upgrade || index < 0 || index >= static_cast<int>(offers.size())) return;
    const ModuleType type = offers[index];
    const int destination = moduleDestination(type);
    if (destination < 0) return;

    auto& slot = equipment[destination];
    slot.type = type;
    ++slot.tier;
    updateEquipment();
    offers.fill(ModuleType::None);
    level = std::min(1000000, level + 1);
    statusMessage = std::string(moduleName(type)) + " NIVEL " + std::to_string(slot.tier);
    startSector();
}

void Game3D::skipUpgrade() {
    if (phase != Phase::Upgrade) return;
    offers.fill(ModuleType::None);
    level = std::min(1000000, level + 1);
    statusMessage = "EQUIPO CONSERVADO - NIVEL " + std::to_string(level);
    startSector();
}

void Game3D::openHangar() {
    if (phase != Phase::Menu && phase != Phase::ShipSelect) return;
    hangarReturn = phase;
    phase = Phase::Hangar;
    statusMessage = "ELIGE UNA PINTURA PARA TU NAVE";
}

void Game3D::openSettings() {
    if (phase != Phase::Menu && phase != Phase::Paused) return;
    panelReturn = phase;
    settingsFocus = 0;
    phase = Phase::Settings;
}

void Game3D::openSlots() {
    if (phase != Phase::Menu && phase != Phase::ShipSelect && phase != Phase::Hangar) return;
    panelReturn = phase;
    phase = Phase::Slots;
    slotRewardSkin = -1;
    slotRewardCredits = 0;
    slotTime = 0;
    statusMessage = u8"PUEDES GANAR UNA PINTURA O CRÉDITOS";
}

void Game3D::closePanel() {
    if (phase == Phase::Slots) {
        if (slotSpinning) { statusMessage = "ESPERA A QUE TERMINEN LOS RODILLOS"; return; }
        phase = panelReturn;
    } else if (phase == Phase::Settings) phase = panelReturn;
    else if (phase == Phase::Hangar) phase = hangarReturn;
    else if (phase == Phase::ShipSelect) phase = Phase::Menu;
}

void Game3D::cycleSkin(int direction) {
    if ((phase != Phase::Hangar && phase != Phase::Menu) || direction == 0) return;
    const int step = direction > 0 ? 1 : -1;
    int selected = currentSkin();
    for (int attempt = 0; attempt < SkinCount; ++attempt) {
        selected = (selected + SkinCount + step) % SkinCount;
        if (skinUnlocked(selected)) break;
    }
    equipSkin(selected);
}

void Game3D::equipSkin(int selected) {
    if ((phase != Phase::Hangar && phase != Phase::Menu) || !skinUnlocked(selected)) return;
    const int ship = std::clamp(selectedShip, 0, 2);
    if (profile.selectedSkins[ship] != selected) {
        profile.selectedSkins[ship] = selected;
        ++profile.revision;
    }
    statusMessage = std::string("PINTURA EQUIPADA: ") + skinName(selected);
}

void Game3D::spinSlots() {
    if (phase != Phase::Slots || slotSpinning) return;
    if (profile.credits < SlotCost) {
        statusMessage = u8"NECESITAS 60 CRÉDITOS. CONSÍGUELOS SUPERANDO SECTORES.";
        return;
    }
    profile.credits -= SlotCost;
    profile.spins = std::clamp(profile.spins, 0, 999999) + 1;
    profile.pity = std::clamp(profile.pity, 0, 2) + 1;
    std::vector<int> locked;
    for (int skin = 1; skin < SkinCount; ++skin) if (!skinUnlocked(skin)) locked.push_back(skin);
    const unsigned roll = randomNext(profile.rngState) % 100;
    const bool guarantee = !locked.empty() && profile.pity >= 3;
    slotRewardSkin = -1;
    slotRewardCredits = 0;
    if (guarantee || roll < 68) {
        const int skin = guarantee ? locked[randomNext(profile.rngState) % locked.size()] :
            1 + int(randomNext(profile.rngState) % (SkinCount - 1));
        reels = {skin, skin, skin};
        if (!skinUnlocked(skin)) {
            profile.unlockedSkins |= 1u << skin;
            profile.pity = 0;
            slotRewardSkin = skin;
        } else slotRewardCredits = 35;
    } else {
        slotRewardCredits = 30 + int(randomNext(profile.rngState) % 5) * 20;
        for (auto& reel : reels) reel = int(randomNext(profile.rngState) % SkinCount);
        if (reels[0] == reels[1] && reels[1] == reels[2]) reels[2] = (reels[2] + 1) % SkinCount;
    }
    profile.credits = std::min(1000000, std::clamp(profile.credits, 0, 1000000) + slotRewardCredits);
    const std::uint32_t completeCollection = (1u << SkinCount) - 1u;
    if ((profile.unlockedSkins & completeCollection) == completeCollection) profile.pity = 0;
    // Cobro y premio son atomicos: cerrar la app durante el giro no los duplica.
    ++profile.revision;
    slotSpinning = true;
    slotTime = 0;
    statusMessage = "RODILLOS EN MARCHA...";
}

void Game3D::advanceUi(float dt) {
    if (!std::isfinite(dt) || dt <= 0) return;
    uiTime = std::fmod(uiTime + dt, 36000.f);
    if (!slotSpinning) return;
    slotTime += dt;
    if (slotTime >= 2.2f) {
        slotSpinning = false;
        slotTime = 2.2f;
        statusMessage = slotRewardSkin >= 0 ? std::string("NUEVA PINTURA: ") + skinName(slotRewardSkin) :
            std::string("PREMIO: ") + std::to_string(slotRewardCredits) + u8" CRÉDITOS";
    }
}

const Enemy* Game3D::aimTarget() const {
    const Enemy* target = nullptr;
    float bestDistance = 1e9f;
    for (const auto& enemy : enemies) {
        if (!enemy.alive || enemy.timer < 0 || enemy.pos.y <= player.y + 1.f) continue;
        const float dx = enemy.pos.x - player.x, dz = enemy.z - playerZ;
        const float error = std::sqrt(dx * dx + dz * dz);
        if (error > AimTolerance + enemy.radius) continue;
        const float distance = error + (enemy.pos.y - player.y) * .015f;
        if (distance < bestDistance) {
            target = &enemy;
            bestDistance = distance;
        }
    }
    return target;
}

void Game3D::reset() {
    const int ship = selectedShip, record = std::max(bestScore, score);
    const Weapon selectedWeapon = weapon;
    const PlayerProfile savedProfile = profile;
    *this = Game3D{};
    selectedShip = std::clamp(ship, 0, 2);
    bestScore = record;
    weapon = selectedWeapon;
    profile = savedProfile;
    phase = Phase::Playing;
    startWave();
}

void Game3D::returnToMenu() {
    const int ship = selectedShip, record = std::max(bestScore, score);
    const Weapon selectedWeapon = weapon;
    const PlayerProfile savedProfile = profile;
    *this = Game3D{};
    selectedShip = std::clamp(ship, 0, 2);
    bestScore = record;
    weapon = selectedWeapon;
    profile = savedProfile;
}

void Game3D::selectShip(int ship) {
    if ((phase == Phase::Menu || phase == Phase::ShipSelect || phase == Phase::Hangar) &&
        ship >= 0 && ship < 3) selectedShip = ship;
}

void Game3D::selectWeapon(int index) {
    if (index >= 0 && index < 4) weapon = static_cast<Weapon>(index);
}

void Game3D::pause() {
    if (phase == Phase::Playing) phase = Phase::Paused;
    else if (phase == Phase::Paused) phase = Phase::Playing;
}

int Game3D::remaining() const {
    return static_cast<int>(std::count_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive; }));
}

void Game3D::startWave() {
    stage = Stage::Combat;
    stageTime = 0;
    stageDuration = 0;
    enemies.clear();
    bullets.clear();
    obstacles.clear();
    nextAttacker = 0;
    enemyFireClock = 3.8f;
    diveClock = 5.f;
    const int cycle = difficultyCycle(*this);
    const int columns = rogueMode ? std::clamp(wave + 3 + cycle, 4, 6) : wave + 3;
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < columns; ++column) {
            Enemy enemy;
            enemy.id = nextId++;
            enemy.type = row == 2 ? 1 : 0;
            enemy.hp = enemy.maxHp = rogueMode ? 1 + std::min(cycle / 2, 7) +
                (enemy.type == 1 ? 1 + std::min(cycle / 3, 4) : 0) : wave == 3 && enemy.type == 1 ? 2 : 1;
            enemy.slot = {(column - (columns - 1) * .5f) * 2.5f, 15.f + row * 5.f};
            enemy.slotZ = -1.8f + row * 2.7f;
            const float side = column % 2 == 0 ? -1.f : 1.f;
            enemy.start = {side * (11.f + row), 35.f + row * 4.f};
            enemy.startZ = column % 2 == 0 ? 6.5f : -4.5f;
            enemy.pos = enemy.previous = enemy.start;
            enemy.z = enemy.previousZ = enemy.startZ;
            enemy.timer = -(row * columns + column) * .075f;
            enemies.push_back(enemy);
        }
    }
}

void Game3D::startEvasion() {
    stage = Stage::Evasion;
    stageTime = 0;
    stageDuration = rogueMode ? 10.f + 1.5f * std::min(difficultyCycle(*this), 5) : wave == 1 ? 12.f : 15.f;
    enemies.clear();
    bullets.clear();
    obstacles.clear();
    obstacleClock = 1.f;
    obstacleBurst = 0;
    invulnerable = std::max(invulnerable, 1.5f);
}

void Game3D::startBoss() {
    stage = Stage::Boss;
    stageTime = 0;
    stageDuration = 0;
    enemies.clear();
    bullets.clear();
    obstacles.clear();
    enemyFireClock = 3.5f;
    bossOrbit = 0;
    if (rogueMode) bossMaxHealth = 36 + 18 * std::min(difficultyCycle(*this), 18);
    bossHealth = bossMaxHealth;
    Enemy boss;
    boss.id = nextId++;
    boss.type = 2;
    boss.hp = boss.maxHp = bossMaxHealth;
    boss.radius = BossHitRadius;
    boss.slot = {0, 24};
    boss.slotZ = 1.1f;
    boss.start = {0, 48};
    boss.startZ = 6.f;
    boss.pos = boss.previous = boss.start;
    boss.z = boss.previousZ = boss.startZ;
    enemies.push_back(boss);
}

float Game3D::hitTime(Vec2 a0, Vec2 a1, Vec2 b0, Vec2 b1, float radius) {
    return hitTime3D(a0, a1, 0, 0, b0, b1, 0, 0, radius);
}

float Game3D::hitTime3D(Vec2 a0, Vec2 a1, float za0, float za1,
    Vec2 b0, Vec2 b1, float zb0, float zb1, float radius) {
    const float x = a0.x - b0.x, y = a0.y - b0.y, z = za0 - zb0;
    const float vx = a1.x - a0.x - b1.x + b0.x;
    const float vy = a1.y - a0.y - b1.y + b0.y;
    const float vz = za1 - za0 - zb1 + zb0;
    const float c = x * x + y * y + z * z - radius * radius;
    const float a = vx * vx + vy * vy + vz * vz;
    if (c <= 0) return 0;
    if (a < 1e-10f) return -1;
    const float b = 2.f * (x * vx + y * vy + z * vz);
    const float discriminant = b * b - 4.f * a * c;
    if (discriminant < 0) return -1;
    const float t = (-b - std::sqrt(discriminant)) / (2.f * a);
    return t >= 0 && t <= 1 ? t : -1;
}

void Game3D::addEffect(Vec2 pos, float z, bool playerHit, float size) {
    if (sparks.size() >= 128) sparks.erase(sparks.begin());
    sparks.push_back({pos, 0, playerHit, z, .55f, size});
}

void Game3D::clearCombo() {
    hitStreak = 0;
    multiplier = 1;
}

void Game3D::damage(float amount) {
    if (invulnerable > 0 || respawn > 0 || lives <= 0 || (rogueMode && health <= 0)) return;
    if (rogueMode) {
        const float reduction = std::min(.55f, .09f * modulePower(ModuleType::Armour));
        health = std::max(0.f, health - amount * (1.f - reduction));
        regenDelay = 5.f;
        invulnerable = .7f;
        if (health <= 0) lives = 0;
    } else {
        --lives;
        respawn = .7f;
        invulnerable = 1.8f;
    }
    damageFlash = .35f;
    clearCombo();
    addEffect(player, playerZ, true, 1.2f);
}

void Game3D::firePlayer(Weapon mode) {
    const int count = mode == Weapon::Double ? 2 : mode == Weapon::Triple ? 3 : 1;
    for (int index = 0; index < count; ++index) {
        const float spread = index - (count - 1) * .5f;
        Bullet shot;
        shot.id = nextId++;
        shot.salvo = shots + 1;
        shot.pos = {player.x + (mode == Weapon::Double ? spread * .56f : 0), player.y + .9f};
        shot.previous = shot.pos;
        shot.z = shot.previousZ = playerZ;
        shot.kind = static_cast<int>(mode);
        if (rogueMode) shot.damage += modulePower(ModuleType::Damage);
        shot.velocityX = mode == Weapon::Triple ? spread * 2.8f : 0;
        shot.velocityY = std::sqrt(PlayerShotSpeed * PlayerShotSpeed - shot.velocityX * shot.velocityX);
        if (mode == Weapon::Missile) {
            shot.damage = 4 + (rogueMode ? modulePower(ModuleType::Damage) + 2 * modulePower(ModuleType::Missile) : 0);
            shot.radius = .24f;
            shot.velocityY = 23.f;
            if (const Enemy* target = aimTarget()) {
                const float dx = target->pos.x - shot.pos.x;
                const float dy = target->pos.y - shot.pos.y;
                const float dz = target->z - shot.z;
                const float travel = std::sqrt(dx * dx + dy * dy + dz * dz) / 23.f;
                shot.velocityX = dx / travel;
                shot.velocityY = dy / travel;
                shot.velocityZ = dz / travel;
            }
        }
        bullets.push_back(shot);
    }
    ++shots;
}

void Game3D::movePlayer(const Input& input, float dt) {
    previousPlayer = player;
    previousPlayerZ = playerZ;
    fireClock = std::max(0.f, fireClock - dt);
    specialCooldown = std::max(0.f, specialCooldown - dt);
    if (respawn > 0) {
        respawn = std::max(0.f, respawn - dt);
        if (respawn == 0) {
            player = previousPlayer = {0, -4};
            playerZ = previousPlayerZ = 0;
        }
        return;
    }
    invulnerable = std::max(0.f, invulnerable - dt);
    float dx = float(input.right) - float(input.left);
    float dz = float(input.up) - float(input.down);
    const float length = std::sqrt(dx * dx + dz * dz);
    if (length > 1.f) {
        dx /= length;
        dz /= length;
    }
    const float flightSpeed = rogueMode ? std::min(9.5f, 6.f * (1.f + .08f * modulePower(ModuleType::Engine))) : 6.f;
    player.x = std::clamp(player.x + dx * flightSpeed * dt, -PlayerLimitX, PlayerLimitX);
    playerZ = std::clamp(playerZ + dz * flightSpeed * dt, PlayerMinZ, PlayerMaxZ);
    if (stage == Stage::Evasion) return;
    const auto active = std::count_if(bullets.begin(), bullets.end(), [](const Bullet& bullet) { return bullet.alive && bullet.ally; });
    if (active >= 48) return;
    if (input.fire && fireClock == 0) {
        firePlayer(weapon);
        fireClock = weaponCadence(weapon) / (rogueMode ? 1.f + .16f * modulePower(ModuleType::FireRate) : 1.f);
    }
    if (input.special && specialCooldown == 0) {
        firePlayer(Weapon::Missile);
        specialCooldown = rogueMode ? std::max(1.5f, 4.f / (1.f + .22f * modulePower(ModuleType::Missile))) : 4.f;
    }
}

void Game3D::fireEnemy(const Enemy& enemy, float offsetX, float offsetZ) {
    if (enemy.pos.y <= player.y + 2.f) return;
    const float dx = player.x + offsetX - enemy.pos.x;
    const float dy = player.y - enemy.pos.y;
    const float dz = playerZ + offsetZ - enemy.z;
    const float travel = std::sqrt(dx * dx + dy * dy + dz * dz) / EnemyShotSpeed;
    Bullet shot;
    shot.id = nextId++;
    shot.ally = false;
    shot.pos = shot.previous = enemy.pos;
    shot.z = shot.previousZ = enemy.z;
    shot.velocityX = dx / travel;
    shot.velocityY = dy / travel;
    shot.velocityZ = dz / travel;
    shot.radius = .17f;
    shot.ttl = travel + .5f;
    bullets.push_back(shot);
}

void Game3D::moveEnemies(float dt) {
    const float speedScale = rogueMode ? 1.f + .07f * std::min(difficultyCycle(*this), 8) : 1.f;
    for (auto& enemy : enemies) {
        enemy.previous = enemy.pos;
        enemy.previousZ = enemy.z;
        enemy.velocityX = enemy.velocityY = enemy.velocityZ = 0;
        if (!enemy.alive) continue;
        enemy.timer += dt * speedScale;
        enemy.hitFlash = std::max(0.f, enemy.hitFlash - dt);
        if (enemy.timer < 0) continue;
        const Point3 start{enemy.start.x, enemy.start.y, enemy.startZ};
        const Point3 slot{enemy.slot.x, enemy.slot.y, enemy.slotZ};
        const Point3 formation = enemy.type == 2 ? slot : formationPosition(enemy, stageTime);
        const float side = enemy.id % 2 == 0 ? -1.f : 1.f;
        if (enemy.phase == EnemyPhase::Entering) {
            place(enemy, bezier(start, {start.x * .9f, 22, start.z},
                {slot.x - side * 2.f, slot.y + 5.f, slot.z + 2.f}, formation, enemy.timer / 2.4f));
            if (enemy.timer >= 2.4f) beginPath(enemy, EnemyPhase::Formation);
        } else if (enemy.type == 2) {
            const float speed = bossHealth <= bossMaxHealth / 2 ? .6f : .4f;
            // Integrating the phase avoids a position jump when the boss accelerates.
            bossOrbit += speed * dt * speedScale;
            enemy.pos = {std::sin(bossOrbit) * 4.8f, 24.f + std::sin(enemy.timer * .3f) * 2.f};
            enemy.z = 1.1f + std::sin(enemy.timer * .55f) * 2.1f;
            enemy.phase = enemyFireClock < .65f ? EnemyPhase::Warning : EnemyPhase::Formation;
        } else if (enemy.phase == EnemyPhase::Formation || enemy.phase == EnemyPhase::Warning) {
            place(enemy, formation);
            if (enemy.phase == EnemyPhase::Warning && enemy.timer >= .8f) {
                beginPath(enemy, EnemyPhase::Diving);
                enemy.targetX = player.x;
                enemy.targetZ = playerZ;
            }
        } else if (enemy.phase == EnemyPhase::Diving) {
            const Point3 end{std::clamp(enemy.targetX + side * 3.f, -10.f, 10.f), -7.f, enemy.targetZ - .7f};
            place(enemy, bezier(start, {start.x + side * 4.f, start.y - 3.f, start.z + 2.7f},
                {enemy.targetX, 0, enemy.targetZ}, end, enemy.timer / 3.2f));
            if (!enemy.shot && enemy.timer > 1.f) {
                fireEnemy(enemy);
                enemy.shot = true;
            }
            if (enemy.timer >= 3.2f) beginPath(enemy, EnemyPhase::Returning);
        } else if (enemy.phase == EnemyPhase::Returning) {
            place(enemy, bezier(start, {side * 12.f, -6.f, start.z + 4.f},
                {side * 10.f, slot.y + 8.f, slot.z + 3.f}, formation, enemy.timer / 2.6f));
            if (enemy.timer >= 2.6f) beginPath(enemy, EnemyPhase::Formation);
        }
        enemy.velocityX = (enemy.pos.x - enemy.previous.x) / dt;
        enemy.velocityY = (enemy.pos.y - enemy.previous.y) / dt;
        enemy.velocityZ = (enemy.z - enemy.previousZ) / dt;
    }
    enemyFireClock -= dt;
    if (enemyFireClock <= 0) {
        // Una pareja dispara desde dos posiciones reales de la formación. Guardamos
        // el punto de partida antes de girar el turno para no contar dos veces al último rival.
        int attackersLeft = rogueMode && stage == Stage::Combat && profile.difficulty == Difficulty::Hard ? 2 : 1;
        const std::size_t firstAttacker = nextAttacker;
        for (std::size_t offset = 0; offset < enemies.size() && attackersLeft > 0; ++offset) {
            const std::size_t index = (firstAttacker + offset) % enemies.size();
            const auto& enemy = enemies[index];
            if (!enemy.alive || enemy.timer < 0 || enemy.phase == EnemyPhase::Entering) continue;
            if (enemy.type == 2) {
                const int spread = bossHealth <= bossMaxHealth / 2 ? 2 : 1;
                for (int shot = -spread; shot <= spread; ++shot)
                    fireEnemy(enemy, shot * 1.2f, shot % 2 == 0 ? 0.f : .7f);
            } else {
                fireEnemy(enemy);
            }
            nextAttacker = static_cast<int>((index + 1) % enemies.size());
            --attackersLeft;
        }
        enemyFireClock = stage == Stage::Boss ? 1.9f : 2.6f - wave * .3f;
        if (rogueMode) enemyFireClock = std::max(.8f, enemyFireClock / (1.f + .1f * difficultyCycle(*this)));
    }
    if (stage != Stage::Combat) return;
    diveClock -= dt;
    if (diveClock > 0) return;
    const auto active = std::count_if(enemies.begin(), enemies.end(), [](const Enemy& enemy) {
        return enemy.alive && (enemy.phase == EnemyPhase::Warning || enemy.phase == EnemyPhase::Diving || enemy.phase == EnemyPhase::Returning);
    });
    if (active < 2) {
        for (std::size_t offset = 0; offset < enemies.size(); ++offset) {
            auto& enemy = enemies[(nextAttacker + offset) % enemies.size()];
            if (!enemy.alive || enemy.phase != EnemyPhase::Formation) continue;
            beginPath(enemy, EnemyPhase::Warning);
            break;
        }
    }
    diveClock = 3.6f - wave * .4f;
    if (rogueMode) diveClock = std::max(1.4f, diveClock / (1.f + .09f * difficultyCycle(*this)));
}

void Game3D::moveObstacles(float dt) {
    obstacleClock -= dt;
    if (obstacleClock <= 0 && stageTime < stageDuration - 4.4f) {
        // Shift successive groups in both axes: the old fixed grid left safe
        // places between rocks and along the boundaries for the entire phase.
        // The broad opening stays inside the flight limits and bounces gently.
        const float offsetsX[]{-.95f, .95f, .95f, -.95f};
        const float offsetsZ[]{-.825f, -.825f, .825f, .825f};
        const float offsetX = offsetsX[obstacleBurst % 4];
        const float offsetZ = offsetsZ[obstacleBurst % 4];
        const int columnPhase = obstacleBurst % 4;
        const int rowPhase = (obstacleBurst / 2 + wave - 1) % 4;
        const int gapColumn = 1 + (columnPhase <= 2 ? columnPhase : 4 - columnPhase);
        const int gapRow = rowPhase <= 2 ? rowPhase : 4 - rowPhase;
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 5; ++column) {
                if (column == gapColumn && row == gapRow) continue;
                Obstacle obstacle;
                obstacle.id = nextId++;
                obstacle.pos = obstacle.previous = {(column - 2) * 3.f + offsetX, 40.f};
                obstacle.z = obstacle.previousZ = -2.35f + row * 3.f + offsetZ;
                if (rogueMode) obstacle.velocityY *= 1.f + .04f * std::min(difficultyCycle(*this), 6);
                obstacles.push_back(obstacle);
            }
        }
        ++obstacleBurst;
        obstacleClock = rogueMode ? std::max(1.45f, 1.8f / (1.f + .04f * difficultyCycle(*this))) : 1.8f;
    }
    for (auto& obstacle : obstacles) {
        obstacle.previous = obstacle.pos;
        obstacle.previousZ = obstacle.z;
        obstacle.pos.y += obstacle.velocityY * dt;
    }
}

void Game3D::resolveContacts(float dt) {
    enum class Kind { ShotEnemy, ShotPlayer, EnemyPlayer, ObstaclePlayer };
    struct Contact { float time; Kind kind; int first, second, id; };
    std::vector<Contact> contacts;
    for (int index = 0; index < static_cast<int>(bullets.size()); ++index) {
        const auto& bullet = bullets[index];
        if (!bullet.alive) continue;
        // Expiring shots only see the part of the target's path during their lifetime.
        const float activeFraction = std::clamp(1.f + std::min(0.f, bullet.ttl) / dt, 0.f, 1.f);
        if (bullet.ally) {
            for (int other = 0; other < static_cast<int>(enemies.size()); ++other) {
                const auto& enemy = enemies[other];
                if (!enemy.alive || enemy.timer < 0) continue;
                const Vec2 end{enemy.previous.x + (enemy.pos.x - enemy.previous.x) * activeFraction,
                    enemy.previous.y + (enemy.pos.y - enemy.previous.y) * activeFraction};
                const float endZ = enemy.previousZ + (enemy.z - enemy.previousZ) * activeFraction;
                const float hit = enemyHitTime(bullet.previous, bullet.pos, bullet.previousZ, bullet.z,
                    enemy, end, endZ, bullet.radius);
                if (hit >= 0) contacts.push_back({hit * activeFraction, Kind::ShotEnemy, index, other, enemy.id});
            }
        } else if (respawn == 0) {
            const Vec2 end{previousPlayer.x + (player.x - previousPlayer.x) * activeFraction,
                previousPlayer.y + (player.y - previousPlayer.y) * activeFraction};
            const float endZ = previousPlayerZ + (playerZ - previousPlayerZ) * activeFraction;
            const float hit = hitTime3D(bullet.previous, bullet.pos, bullet.previousZ, bullet.z,
                previousPlayer, end, previousPlayerZ, endZ, PlayerRadius + bullet.radius);
            if (hit >= 0) contacts.push_back({hit * activeFraction, Kind::ShotPlayer, index, -1, bullet.id});
        }
    }
    if (respawn == 0) {
        for (int index = 0; index < static_cast<int>(enemies.size()); ++index) {
            const auto& enemy = enemies[index];
            if (!enemy.alive || enemy.timer < 0) continue;
            const float hit = enemyHitTime(previousPlayer, player, previousPlayerZ, playerZ,
                enemy, enemy.pos, enemy.z, PlayerRadius);
            if (hit >= 0) contacts.push_back({hit, Kind::EnemyPlayer, index, -1, enemy.id});
        }
        for (int index = 0; index < static_cast<int>(obstacles.size()); ++index) {
            const auto& obstacle = obstacles[index];
            if (!obstacle.alive) continue;
            const float hit = hitTime3D(obstacle.previous, obstacle.pos, obstacle.previousZ, obstacle.z,
                previousPlayer, player, previousPlayerZ, playerZ, obstacle.radius + PlayerRadius);
            if (hit >= 0) contacts.push_back({hit, Kind::ObstaclePlayer, index, -1, obstacle.id});
        }
    }
    std::sort(contacts.begin(), contacts.end(), [](const Contact& first, const Contact& second) {
        if (first.time != second.time) return first.time < second.time;
        if (first.id != second.id) return first.id < second.id;
        if (first.kind != second.kind) return first.kind < second.kind;
        return first.first < second.first;
    });
    for (const auto& contact : contacts) {
        if (contact.kind == Kind::ShotEnemy) {
            auto& bullet = bullets[contact.first];
            auto& enemy = enemies[contact.second];
            if (!bullet.alive || !enemy.alive) continue;
            bullet.alive = false;
            ++hits;
            // A double/triple trigger is one attempt. Its unused pellets must
            // not cancel the reward earned by a pellet that actually hit.
            if (bullet.salvo > 0) for (auto& sibling : bullets)
                if (sibling.ally && sibling.salvo == bullet.salvo) sibling.salvoHit = true;
            enemy.hp = std::max(0, enemy.hp - bullet.damage);
            enemy.hitFlash = .12f;
            addEffect(bullet.pos, bullet.z, false, enemy.hp == 0 ? .9f : .35f);
            if (enemy.type == 2) bossHealth = enemy.hp;
            if (enemy.hp != 0) continue;
            enemy.alive = false;
            ++kills;
            ++hitStreak;
            multiplier = std::min(3, 1 + hitStreak / 3);
            int points = enemy.type == 2 ? 2000 : enemy.type == 1 ? 150 : 100;
            if (enemy.phase == EnemyPhase::Diving) points = points * 3 / 2;
            score += points * multiplier;
            bestScore = std::max(bestScore, score);
        } else if (contact.kind == Kind::ShotPlayer) {
            auto& bullet = bullets[contact.first];
            if (!bullet.alive) continue;
            bullet.alive = false;
            damage();
        } else if (contact.kind == Kind::EnemyPlayer) {
            auto& enemy = enemies[contact.first];
            if (!enemy.alive) continue;
            damage(30.f);
            if (enemy.type != 2) {
                enemy.alive = false;
                ++kills;
                addEffect(enemy.pos, enemy.z, false, .9f);
            }
        } else {
            auto& obstacle = obstacles[contact.first];
            if (!obstacle.alive) continue;
            obstacle.alive = false;
            damage(30.f);
            addEffect(obstacle.pos, obstacle.z, false, 1.4f);
        }
    }
}

void Game3D::update(const Input& input, float dt) {
    if (phase != Phase::Playing || !std::isfinite(dt) || dt <= 0) return;
    if (rogueMode && health <= 0) {
        health = 0;
        lives = 0;
        phase = Phase::Defeat;
        bullets.clear();
        return;
    }
    if (rogueMode) {
        const float waiting = regenDelay;
        regenDelay = std::max(0.f, regenDelay - dt);
        const float activeTime = std::max(0.f, dt - waiting);
        health = std::min(maxHealth, health + regenRate * activeTime);
    }
    time += dt;
    stageTime += dt;
    damageFlash = std::max(0.f, damageFlash - dt);
    for (auto& effect : sparks) effect.age += dt;
    sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& effect) {
        return effect.age >= effect.duration;
    }), sparks.end());
    movePlayer(input, dt);
    if (stage == Stage::Evasion) moveObstacles(dt);
    else moveEnemies(dt);
    for (auto& bullet : bullets) {
        if (!bullet.alive || bullet.ttl <= 0) {
            bullet.alive = false;
            continue;
        }
        bullet.previous = bullet.pos;
        bullet.previousZ = bullet.z;
        const float activeTime = std::min(dt, bullet.ttl);
        bullet.pos.x += bullet.velocityX * activeTime;
        bullet.pos.y += bullet.forwardSpeed() * activeTime;
        bullet.z += bullet.velocityZ * activeTime;
        bullet.ttl -= dt;
    }
    resolveContacts(dt);
    for (const auto& bullet : bullets) {
        if (!bullet.ally || !bullet.alive || !retired(bullet) || bullet.salvoHit) continue;
        const bool pending = bullet.salvo > 0 && std::any_of(bullets.begin(), bullets.end(), [&](const Bullet& sibling) {
            return sibling.ally && sibling.salvo == bullet.salvo && !retired(sibling);
        });
        if (!pending) clearCombo();
    }
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(), retired), bullets.end());
    obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(), [](const Obstacle& obstacle) {
        return !obstacle.alive || obstacle.pos.y < -6.f;
    }), obstacles.end());
    // Defeat has priority even when a final hit or stage timer expires in this step.
    if (lives == 0) {
        phase = Phase::Defeat;
    } else if (rogueMode) {
        if ((stage == Stage::Evasion && stageTime >= stageDuration) ||
            (stage != Stage::Evasion && remaining() == 0)) finishSector();
    } else if (stage == Stage::Evasion && stageTime >= stageDuration) {
        ++wave;
        startWave();
    } else if (stage != Stage::Evasion && remaining() == 0) {
        if (stage == Stage::Boss) phase = Phase::Victory;
        else if (wave < 3) startEvasion();
        else startBoss();
    }
    if (phase != Phase::Playing) bullets.clear();
}
}
