#include "Game3D.h"
#include "GameCamera3D.h"
#include "CombatPace.h"
#include "EnemyFlight.h"
#include "EnemyAim.h"
#include <algorithm>
#include <cmath>

namespace galaga {
namespace {
using flight::Point3;

std::uint32_t randomNext(std::uint32_t& state) {
    if (!state) {
        state = 0xA17E5u;
    }
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int difficultyCycle(const Game3D& game) {
    // Cada jefe cierra cuatro sectores. En difícil la formación inicial ya tiene
    // la presión del segundo ciclo, aunque la incursión siga empezando en el sector 1.
    const int completedCycles = (std::max(game.level, 1) - 1) / 4;
    int cycle = completedCycles;
    if (game.profile.difficulty == Difficulty::Hard) {
        ++cycle;
    }
    return std::min(cycle, 20);
}

Point3 formationPosition(const Enemy& enemy, float time) {
    return {enemy.slot.x + std::sin(time * 0.7f + enemy.id) * 0.25f,
            enemy.slot.y + std::sin(time * 0.5f + enemy.id) * 0.6f,
            enemy.slotZ + std::sin(time * 0.7f + enemy.id * 0.3f) * 0.2f};
}

bool isFrontOfColumn(const Enemy& candidate, const std::vector<Enemy>& enemies) {
    // Al disparar desde un puesto, cada columna reserva el tiro a su primera
    // nave viva. El índice de fila se conserva aunque esa nave salga en picado.
    return std::none_of(enemies.begin(), enemies.end(), [&](const Enemy& other) {
        return other.alive && other.column == candidate.column && other.row < candidate.row;
    });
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
        case Weapon::Double:
            return 0.24f;
        case Weapon::Triple:
            return 0.32f;
        case Weapon::Missile:
            return 0.85f;
        default:
            return 0.18f;
    }
}

bool retired(const Bullet& bullet) {
    return !bullet.alive || bullet.ttl <= 0 || bullet.pos.y > 55.0f || bullet.pos.y < -5.3f ||
           std::abs(bullet.pos.x) > 18.0f || bullet.z < -12.0f || bullet.z > 14.0f;
}

float enemyHitTime(Vec2 start,
                   Vec2 end,
                   float startZ,
                   float endZ,
                   const Enemy& enemy,
                   Vec2 enemyEnd,
                   float enemyEndZ,
                   float otherRadius) {
    if (enemy.type != 2) {
        return Game3D::hitTime3D(start, end, startZ, endZ, enemy.previous, enemyEnd, enemy.previousZ,
                                 enemyEndZ, enemy.radius + otherRadius);
    }

    // Scale relative movement into a unit sphere. Expanding each semiaxis
    // includes the projectile/player radius without giving the wide wings
    // an equally tall, invisible collision volume.
    const Point3 axes{Game3D::BossHitRadius + otherRadius, Game3D::BossHitDepth + otherRadius,
                      Game3D::BossHitHeight + otherRadius};
    const Vec2 relativeStart{(start.x - enemy.previous.x) / axes.x, (start.y - enemy.previous.y) / axes.y};
    const Vec2 relativeEnd{(end.x - enemyEnd.x) / axes.x, (end.y - enemyEnd.y) / axes.y};
    const float relativeStartZ = (startZ - enemy.previousZ) / axes.z;
    const float relativeEndZ = (endZ - enemyEndZ) / axes.z;
    return Game3D::hitTime3D(relativeStart, relativeEnd, relativeStartZ, relativeEndZ, {}, {}, 0, 0, 1.0f);
}
}

float Bullet::forwardSpeed() const {
    if (velocityX != 0 || velocityY != 0 || velocityZ != 0) {
        return velocityY;
    }
    if (ally) {
        return Game3D::PlayerShotSpeed;
    }
    return -Game3D::EnemyShotSpeed;
}

const char* Game3D::skinName(int index) {
    static const char* names[]{"ORIGINAL", "ION CIAN", u8"CARMESÍ", "JADE",     "AMATISTA",
                               "SOLAR",    "GLACIAR",  "OBSIDIANA", "SUPERNOVA"};
    return names[std::clamp(index, 0, SkinCount - 1)];
}

const char* Game3D::moduleName(ModuleType type) {
    static const char* names[]{u8"VACÍO", "POTENCIA", "CADENCIA", u8"REGENERACIÓN",
                               "CASCO",   "ESCUDO",   "MOTOR",    "MISILES"};
    return names[std::clamp(int(type), 0, 7)];
}

const char* Game3D::moduleDescription(ModuleType type) {
    static const char* descriptions[]{"RANURA DISPONIBLE",
                                      u8"+1 DE DAÑO POR PROYECTIL",
                                      "+16% DE LA CADENCIA BASE",
                                      "+1,1 DE VIDA/S TRAS 5 S SIN IMPACTOS",
                                      u8"+25 DE VIDA MÁXIMA Y ACTUAL",
                                      u8"BLOQUEA UN 9% DEL DAÑO POR NIVEL",
                                      "+8% DE LA VELOCIDAD BASE",
                                      u8"+2 DE DAÑO POR MISIL. EL ESPECIAL RECARGA ANTES."};
    return descriptions[std::clamp(int(type), 0, 7)];
}

bool Game3D::skinUnlocked(int index) const {
    return index >= 0 && index < SkinCount && (index == 0 || (profile.unlockedSkins & (1u << index)) != 0);
}

int Game3D::currentSkin() const {
    const int selected = profile.selectedSkins[std::clamp(selectedShip, 0, 2)];
    if (skinUnlocked(selected)) {
        return selected;
    }
    return 0;
}

int Game3D::modulePower(ModuleType type) const {
    if (type == ModuleType::None || int(type) < 0 || int(type) > 7) {
        return 0;
    }
    int power = 0;
    for (const auto& slot : equipment) {
        if (slot.type == type) {
            power += std::clamp(slot.tier, 0, MaxModuleTier);
        }
    }
    return std::min(power, 15);
}

int Game3D::moduleDestination(ModuleType type) const {
    if (type <= ModuleType::None || type > ModuleType::Missile) {
        return -1;
    }
    int firstFree = -1;
    for (int i = 0; i < static_cast<int>(equipment.size()); ++i) {
        const auto& slot = equipment[i];
        // La copia de un módulo siempre mejora el instalado, incluso si queda sitio libre.
        if (slot.type == type) {
            if (slot.tier < MaxModuleTier) {
                return i;
            }
            return -1;
        }
        if (firstFree == -1 && slot.type == ModuleType::None) {
            firstFree = i;
        }
    }
    return firstFree;
}

void Game3D::updateEquipment() {
    const float oldMaximum = maxHealth;
    maxHealth = 100.0f + 25.0f * modulePower(ModuleType::Hull);
    health = std::clamp(health + std::max(0.0f, maxHealth - oldMaximum), 0.0f, maxHealth);
    regenRate = 2.0f + 1.1f * modulePower(ModuleType::Regen);
}

int Game3D::threatCycle() const {
    return difficultyCycle(*this) + 1;
}

void Game3D::selectDifficulty(Difficulty mode) {
    if (phase != Phase::Menu && phase != Phase::ShipSelect && phase != Phase::Hangar) {
        return;
    }
    if (mode == profile.difficulty || (mode != Difficulty::Normal && mode != Difficulty::Hard)) {
        return;
    }
    profile.difficulty = mode;
    ++profile.revision;
}

void Game3D::startRun(std::uint32_t seed) {
    reset();
    rogueMode = true;
    runSeed = seed;
    if (runSeed == 0) {
        runSeed = 0xA17E5u;
    }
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
    // Dos formaciones, un corredor de meteoritos y un jefe.
    constexpr int waveBySector[] = {1, 2, 2, 3};
    wave = waveBySector[position];
    invulnerable = std::max(invulnerable, 1.5f);
    respawn = 0;
    player = previousPlayer = {0, -4};
    playerZ = previousPlayerZ = 0;
    flightVelocity = {};
    lateralBrakePause = lateralThrust = 0.0f;
    orbitVelocity = {};
    orbitBrakePause = {};
    sparks.clear();
    if (position == 2) {
        startEvasion();
    } else if (position == 3) {
        startBoss();
    } else {
        startWave();
    }
}

void Game3D::finishSector() {
    if (!rogueMode || phase != Phase::Playing) {
        return;
    }
    lastRewardCredits = 75 + std::min(level, 50) * 5;
    if (stage == Stage::Boss) {
        lastRewardCredits += 100;
    }
    if (stage == Stage::Evasion) {
        lastRewardCredits += 15;
    }
    profile.credits = std::min(1000000, std::clamp(profile.credits, 0, 1000000) + lastRewardCredits);
    profile.bestLevel = std::max(profile.bestLevel, level);
    ++profile.revision;
    std::vector<ModuleType> available;
    for (int value = int(ModuleType::Damage); value <= int(ModuleType::Missile); ++value) {
        const auto type = static_cast<ModuleType>(value);
        if (moduleDestination(type) >= 0) {
            available.push_back(type);
        }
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
    statusMessage = "ELIGE UNA MEJORA";
    if (available.empty()) {
        statusMessage = u8"EQUIPO AL MÁXIMO";
    }
}

void Game3D::chooseUpgrade(int index) {
    if (phase != Phase::Upgrade || index < 0 || index >= static_cast<int>(offers.size())) {
        return;
    }
    const ModuleType type = offers[index];
    const int destination = moduleDestination(type);
    if (destination < 0) {
        return;
    }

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
    if (phase != Phase::Upgrade) {
        return;
    }
    offers.fill(ModuleType::None);
    level = std::min(1000000, level + 1);
    statusMessage = "EQUIPO CONSERVADO - NIVEL " + std::to_string(level);
    startSector();
}

void Game3D::openHangar() {
    if (phase != Phase::Menu && phase != Phase::ShipSelect) {
        return;
    }
    hangarReturn = phase;
    phase = Phase::Hangar;
    statusMessage = "ELIGE UNA PINTURA PARA TU NAVE";
}

void Game3D::openSettings() {
    if (phase != Phase::Menu && phase != Phase::Paused) {
        return;
    }
    panelReturn = phase;
    settingsFocus = 0;
    phase = Phase::Settings;
}

void Game3D::openSlots() {
    if (phase != Phase::Menu && phase != Phase::ShipSelect && phase != Phase::Hangar) {
        return;
    }
    panelReturn = phase;
    phase = Phase::Slots;
    slotRewardSkin = -1;
    slotRewardCredits = 0;
    slotTime = 0;
    statusMessage = u8"PUEDES GANAR UNA PINTURA O CRÉDITOS";
}

void Game3D::closePanel() {
    if (phase == Phase::Slots) {
        if (slotSpinning) {
            statusMessage = "ESPERA A QUE TERMINEN LOS RODILLOS";
            return;
        }
        phase = panelReturn;
    } else if (phase == Phase::Settings) {
        phase = panelReturn;
    } else if (phase == Phase::Hangar) {
        phase = hangarReturn;
    } else if (phase == Phase::ShipSelect) {
        phase = Phase::Menu;
    }
}

void Game3D::cycleSkin(int direction) {
    if ((phase != Phase::Hangar && phase != Phase::Menu) || direction == 0) {
        return;
    }
    int step = -1;
    if (direction > 0) {
        step = 1;
    }
    int selected = currentSkin();
    for (int attempt = 0; attempt < SkinCount; ++attempt) {
        selected = (selected + SkinCount + step) % SkinCount;
        if (skinUnlocked(selected)) {
            break;
        }
    }
    equipSkin(selected);
}

void Game3D::equipSkin(int selected) {
    if ((phase != Phase::Hangar && phase != Phase::Menu) || !skinUnlocked(selected)) {
        return;
    }
    const int ship = std::clamp(selectedShip, 0, 2);
    if (profile.selectedSkins[ship] != selected) {
        profile.selectedSkins[ship] = selected;
        ++profile.revision;
    }
    statusMessage = std::string("PINTURA EQUIPADA: ") + skinName(selected);
}

void Game3D::spinSlots() {
    if (phase != Phase::Slots || slotSpinning) {
        return;
    }
    if (profile.credits < SlotCost) {
        statusMessage = u8"NECESITAS 60 CRÉDITOS. CONSÍGUELOS SUPERANDO SECTORES.";
        return;
    }
    profile.credits -= SlotCost;
    profile.spins = std::clamp(profile.spins, 0, 999999) + 1;
    profile.pity = std::clamp(profile.pity, 0, 2) + 1;
    std::vector<int> locked;
    for (int skin = 1; skin < SkinCount; ++skin) {
        if (!skinUnlocked(skin)) {
            locked.push_back(skin);
        }
    }
    const unsigned roll = randomNext(profile.rngState) % 100;
    const bool guarantee = !locked.empty() && profile.pity >= 3;
    slotRewardSkin = -1;
    slotRewardCredits = 0;
    if (guarantee || roll < 68) {
        const auto draw = randomNext(profile.rngState);
        int skin;
        if (guarantee) {
            skin = locked[draw % locked.size()];
        } else {
            skin = 1 + int(draw % (SkinCount - 1));
        }
        reels = {skin, skin, skin};
        if (!skinUnlocked(skin)) {
            profile.unlockedSkins |= 1u << skin;
            profile.pity = 0;
            slotRewardSkin = skin;
        } else {
            slotRewardCredits = 35;
        }
    } else {
        slotRewardCredits = 30 + int(randomNext(profile.rngState) % 5) * 20;
        for (auto& reel : reels) {
            reel = int(randomNext(profile.rngState) % SkinCount);
        }
        if (reels[0] == reels[1] && reels[1] == reels[2]) {
            reels[2] = (reels[2] + 1) % SkinCount;
        }
    }
    profile.credits = std::min(1000000, std::clamp(profile.credits, 0, 1000000) + slotRewardCredits);
    const std::uint32_t completeCollection = (1u << SkinCount) - 1u;
    if ((profile.unlockedSkins & completeCollection) == completeCollection) {
        profile.pity = 0;
    }
    // Cobro y premio son atomicos: cerrar la app durante el giro no los duplica.
    ++profile.revision;
    slotSpinning = true;
    slotTime = 0;
    statusMessage = "RODILLOS EN MARCHA...";
}

void Game3D::advanceUi(float dt) {
    if (!std::isfinite(dt) || dt <= 0) {
        return;
    }
    uiTime = std::fmod(uiTime + dt, 36000.0f);
    if (!slotSpinning) {
        return;
    }
    slotTime += dt;
    if (slotTime >= 2.2f) {
        slotSpinning = false;
        slotTime = 2.2f;
        if (slotRewardSkin >= 0) {
            statusMessage = std::string("NUEVA PINTURA: ") + skinName(slotRewardSkin);
        } else {
            statusMessage = std::string("PREMIO: ") + std::to_string(slotRewardCredits) + u8" CRÉDITOS";
        }
    }
}

const Enemy* Game3D::pointerTarget(FlightVector& point) const {
    auto ray = pointerAim;
    if (!ray.active && combatCockpit) {
        ray = camera3d::pointerRay(*this, {640, 360});
    }
    const auto& origin = ray.origin;
    const auto& dir = ray.direction;
    const auto axes = shipAxes();
    // En espacio libre apuntamos al plano transversal del sector o del jefe.
    FlightVector center = FormationCenter;
    if (stage == Stage::Boss && !enemies.empty()) {
        const auto& boss = enemies.front();
        center = {boss.pos.x, boss.pos.y, boss.z};
    }
    const float forward = axes.toLocal(dir.x, dir.y, dir.z).y;
    float distance = 32.0f;
    if (forward > 0.001f) {
        const auto localCenter = axes.toLocal(center.x - origin.x, center.y - origin.y, center.z - origin.z);
        distance = localCenter.y / forward;
    }
    distance = std::max(1.0f, distance);
    const Enemy* nearest = nullptr;
    float nearestTime = 1.0f;
    constexpr float range = 250.0f;
    for (const auto& enemy : enemies) {
        if (!enemy.alive || enemy.timer < 0) {
            continue;
        }
        // La selección usa el mismo volumen que la colisión, en su posición actual.
        Enemy stationary = enemy;
        stationary.previous = enemy.pos;
        stationary.previousZ = enemy.z;
        const float t =
            enemyHitTime({origin.x, origin.y}, {origin.x + range * dir.x, origin.y + range * dir.y}, origin.z,
                         origin.z + range * dir.z, stationary, enemy.pos, enemy.z, 0.0f);
        if (t >= 0 && t < nearestTime) {
            nearestTime = t;
            nearest = &enemy;
            distance = t * range;
        }
    }
    point = {origin.x + distance * dir.x, origin.y + distance * dir.y, origin.z + distance * dir.z};
    return nearest;
}

const Enemy* Game3D::aimTarget(float tolerance) const {
    if (sightAim()) {
        FlightVector point;
        return pointerTarget(point);
    }
    if (orbitalFight()) {
        if (enemies.front().alive) {
            return &enemies.front();
        }
        return nullptr;
    }
    const auto axes = shipAxes();
    const Enemy* target = nullptr;
    float bestDistance = 1e9f;
    for (const auto& enemy : enemies) {
        if (!enemy.alive || enemy.timer < 0) {
            continue;
        }
        const auto local = axes.toLocal(enemy.pos.x - player.x, enemy.pos.y - player.y, enemy.z - playerZ);
        const float error = std::hypot(local.x, local.z);
        if (local.y <= 1.0f || error > tolerance + enemy.radius) {
            continue;
        }
        // La mira del cañón marca la primera superficie que cruzaría un disparo.
        // El misil tiene un margen más amplio y favorece la nave mejor centrada.
        float distance;
        if (tolerance == 0.0f) {
            const float halfChordSquared = enemy.radius * enemy.radius - error * error;
            distance = local.y - std::sqrt(std::max(0.0f, halfChordSquared));
        } else {
            distance = error + local.y * 0.015f;
        }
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
    if ((phase == Phase::Menu || phase == Phase::ShipSelect || phase == Phase::Hangar) && ship >= 0 &&
        ship < 3) {
        selectedShip = ship;
    }
}

void Game3D::selectWeapon(int index) {
    if (index >= 0 && index < 4) {
        weapon = static_cast<Weapon>(index);
    }
}

void Game3D::pause() {
    if (phase == Phase::Playing) {
        phase = Phase::Paused;
    } else if (phase == Phase::Paused) {
        phase = Phase::Playing;
    }
}

int Game3D::remaining() const {
    return static_cast<int>(
        std::count_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive; }));
}

const char* Game3D::formationName() const {
    switch (formationShape) {
        case FormationShape::Chevron:
            return "FLECHA";
        case FormationShape::Steps:
            return "ESCALERA";
        case FormationShape::Prism:
            return "PRISMA";
        case FormationShape::Pyramid:
            return u8"PIRÁMIDE";
        default:
            return "CUADRADO";
    }
}

void Game3D::chooseFormation() {
    // En cada bloque de cinco combates, las tres primeras figuras alternan
    // el cuadrado y los dos volúmenes. La flecha y la escalera cierran el bloque.
    int combatWave = wave - 1;
    int gamesPerBlock = 3;
    std::array<FormationShape, 3> shapes{FormationShape::Square, FormationShape::Chevron,
                                         FormationShape::Steps};
    if (rogueMode) {
        const int completedCycles = (level - 1) / 4;
        const int sectorInCycle = (level - 1) % 4;
        combatWave = 2 * completedCycles + sectorInCycle;
        gamesPerBlock = 5;
        shapes = {FormationShape::Square, FormationShape::Prism, FormationShape::Pyramid};
    }
    const int blockGame = combatWave % gamesPerBlock;
    std::uint32_t layoutRng = runSeed ^ (0x9e3779b9u * (1u + combatWave / gamesPerBlock));
    for (int last = 2; last > 0; --last) {
        const auto pick = randomNext(layoutRng) % (last + 1);
        std::swap(shapes[last], shapes[pick]);
    }
    if (blockGame < 3) {
        formationShape = shapes[blockGame];
    } else {
        const bool chevronFirst = (randomNext(layoutRng) & 1u) != 0;
        const bool useChevron = (blockGame == 3 && chevronFirst) || (blockGame == 4 && !chevronFirst);
        formationShape = FormationShape::Steps;
        if (useChevron) {
            formationShape = FormationShape::Chevron;
        }
    }
}

void Game3D::startWave() {
    stage = Stage::Combat;
    stageTime = 0;
    stageDuration = 0;
    enemies.clear();
    bullets.clear();
    obstacles.clear();
    nextAttacker = 0;
    attackWave = 0;
    const CombatPace pace(*this);
    enemyFireClock = 3.8f / pace.speed;
    diveClock = 5.0f / pace.speed;
    formationSide = std::clamp(wave + 3, 4, 5);
    if (rogueMode) {
        formationSide = 5;
        if (profile.difficulty == Difficulty::Hard) {
            formationSide = 6;
        }
    }
    chooseFormation();
    int layers = 1;
    if (flight::hasLayers(formationShape)) {
        layers = flight::VolumeLayers;
    }
    for (int layer = 0; layer < layers; ++layer) {
        for (int row = 0; row < formationSide; ++row) {
            for (int column = 0; column < formationSide; ++column) {
                if (!flight::occupiedFormationSlot(formationShape, row, column, formationSide, layer)) {
                    continue;
                }
                Enemy enemy;
                enemy.id = nextId++;
                enemy.row = row;
                enemy.column = column;
                enemy.layer = layer;
                const bool armoured = row == formationSide - 1;
                enemy.type = 0;
                if (armoured) {
                    enemy.type = 1;
                }
                Point3 slot;
                if (rogueMode) {
                    enemy.maxHp = pace.hull(armoured);
                    slot = flight::formationSlot(formationShape, row, column, formationSide, layer);
                } else {
                    enemy.maxHp = 1;
                    if (wave == 3 && armoured) {
                        enemy.maxHp = 2;
                    }
                    slot = flight::classicFormationSlot(formationShape, row, column, formationSide);
                }
                enemy.hp = enemy.maxHp;
                enemy.slot = {slot.x, slot.y};
                enemy.slotZ = slot.z;
                float entryX = 11.0f + row;
                enemy.startZ = -4.5f;
                if (column % 2 == 0) {
                    entryX = -entryX;
                    enemy.startZ = 6.5f;
                }
                enemy.start = {entryX, 35.0f + row * 4.0f};
                enemy.pos = enemy.previous = enemy.start;
                enemy.z = enemy.previousZ = enemy.startZ;
                enemies.push_back(enemy);
            }
        }
    }
    float arrivalStagger = 0.075f;
    if (rogueMode) {
        arrivalStagger = 1.2f / (enemies.size() - 1);
    }
    for (std::size_t i = 0; i < enemies.size(); ++i) {
        enemies[i].timer = -static_cast<float>(i) * arrivalStagger;
    }
    if (formationOrbit()) {
        orbit = BossOrbit{0.0f, 0.4f, 22.0f};
        formationOffset = {};
        placeOnOrbit();
        previousPlayer = player;
        previousPlayerZ = playerZ;
    }
}

void Game3D::startEvasion() {
    stage = Stage::Evasion;
    stageTime = 0;
    stageDuration = 15.0f;
    if (rogueMode) {
        stageDuration = 10.0f + 1.5f * std::min(difficultyCycle(*this), 5);
    } else if (wave == 1) {
        stageDuration = 12.0f;
    }
    enemies.clear();
    bullets.clear();
    obstacles.clear();
    obstacleClock = 0.5f;
    previousOpening = {0, 0};
    // El sorteo de mejoras no cambia el recorrido de una partida repetida.
    unsigned sector = static_cast<unsigned>(wave);
    if (rogueMode) {
        sector = static_cast<unsigned>(level);
    }
    meteorRng = runSeed ^ (0x9e3779b9u * sector);
    randomNext(meteorRng); // Dispersa semillas consecutivas antes de escoger el primer lado.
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
    if (rogueMode) {
        bossMaxHealth = CombatPace(*this).bossHull();
    }
    bossHealth = bossMaxHealth;
    Enemy boss;
    boss.id = nextId++;
    boss.type = 2;
    boss.hp = boss.maxHp = bossMaxHealth;
    boss.radius = BossHitRadius;
    boss.slot = {0, 24};
    boss.slotZ = 1.1f;
    boss.start = {0, 48};
    boss.startZ = 6.0f;
    boss.pos = boss.previous = boss.start;
    boss.z = boss.previousZ = boss.startZ;
    if (rogueMode) {
        orbit = BossOrbit{};
        bossWave = BossWave{};
        boss.pos = boss.previous = boss.slot;
        boss.z = boss.previousZ = boss.slotZ;
        boss.phase = EnemyPhase::Warning;
    }
    enemies.push_back(boss);
    if (orbitalFight()) {
        placeOnOrbit();
        previousPlayer = player;
        previousPlayerZ = playerZ;
    }
}

void Game3D::placeOnOrbit() {
    const bool block = formationOrbit();
    const auto& first = enemies.front();
    FlightVector center{first.pos.x, first.pos.y, first.z};
    Vec2 strafe{};
    if (block) {
        center = FormationCenter;
        strafe = formationOffset;
    }
    // La órbita gira el plano entero. El desplazamiento dentro del plano
    // permite apuntar a otra celda sin cambiar el centro de la formación.
    const auto local = orbit.axes().toWorld(strafe.x, -orbit.radius, strafe.y);
    player = {center.x + local.x, center.y + local.y};
    playerZ = center.z + local.z;
}

void Game3D::fireBossVolley(const Enemy& boss) {
    // Con media vida o menos, el abanico pasa de tres a cinco trayectorias.
    int spread = 1;
    if (bossHealth <= bossMaxHealth / 2) {
        spread = 2;
    }
    for (int shot = -spread; shot <= spread; ++shot) {
        float height = 0.0f;
        if (shot % 2 != 0) {
            height = 0.7f;
        }
        fireEnemy(boss, shot * 1.2f, height);
    }
}

void Game3D::updateBossWave(const BossOrbit& beforeMove, float dt) {
    auto& boss = enemies.front();
    if (!boss.alive) {
        return;
    }
    const CombatPace pace(*this);
    const float speed = 10.0f * pace.speed;
    const float travelTime = (BossWave::EndRadius - BossWave::StartRadius) / speed;
    const float restTime = BossWave::RestTime / pace.speed;

    float elapsed = 0;
    while (elapsed < dt) {
        const auto wavePhase = bossWave.phase;
        float duration = restTime;
        if (wavePhase == BossWavePhase::Warning) {
            duration = BossWave::WarningTime;
        }
        if (wavePhase == BossWavePhase::Expanding) {
            duration = travelTime;
        }
        const float step = std::min(dt - elapsed, duration - bossWave.age);
        const float newAge = bossWave.age + step;
        if (wavePhase == BossWavePhase::Expanding) {
            const float front = BossWave::StartRadius + speed * newAge;
            const float start = elapsed / dt, end = (elapsed + step) / dt;
            const float dr = orbit.radius - beforeMove.radius;
            const float dl = orbit.elevation - beforeMove.elevation;
            if (!bossWave.touched &&
                bossWave.crosses(bossWave.radius, front, beforeMove.radius + dr * start,
                                 beforeMove.radius + dr * end, beforeMove.elevation + dl * start,
                                 beforeMove.elevation + dl * end, PlayerRadius)) {
                bossWave.touched = true;
                damage(22.0f);
            }
            bossWave.radius = front;
        }
        // A partir de amenaza 2 también dispara mientras se expande la onda.
        if (pace.aimsDuring(wavePhase) && bossWave.age < BossWave::AimedShotTime &&
            newAge >= BossWave::AimedShotTime) {
            fireBossVolley(boss);
        }
        elapsed += step;
        bossWave.age = newAge;
        if (newAge < duration) {
            break;
        }
        bossWave.age = 0;
        if (wavePhase == BossWavePhase::Warning) {
            bossWave.phase = BossWavePhase::Expanding;
        } else if (wavePhase == BossWavePhase::Expanding) {
            bossWave.phase = BossWavePhase::Rest;
        } else {
            auto next = BossWavePattern::EquatorialBelt;
            if (bossWave.pattern == BossWavePattern::EquatorialBelt) {
                next = BossWavePattern::PolarCaps;
            }
            bossWave = BossWave{};
            bossWave.pattern = next;
        }
    }
    const bool aiming = pace.aimsDuring(bossWave.phase) && bossWave.age < BossWave::AimedShotTime;
    boss.phase = EnemyPhase::Formation;
    if (bossWave.phase == BossWavePhase::Warning || aiming) {
        boss.phase = EnemyPhase::Warning;
    }
}

float Game3D::hitTime(Vec2 a0, Vec2 a1, Vec2 b0, Vec2 b1, float radius) {
    return hitTime3D(a0, a1, 0, 0, b0, b1, 0, 0, radius);
}

float Game3D::hitTime3D(
    Vec2 a0, Vec2 a1, float za0, float za1, Vec2 b0, Vec2 b1, float zb0, float zb1, float radius) {
    const float x = a0.x - b0.x, y = a0.y - b0.y, z = za0 - zb0;
    const float vx = a1.x - a0.x - b1.x + b0.x;
    const float vy = a1.y - a0.y - b1.y + b0.y;
    const float vz = za1 - za0 - zb1 + zb0;
    const float c = x * x + y * y + z * z - radius * radius;
    const float a = vx * vx + vy * vy + vz * vz;
    if (c <= 0) {
        return 0;
    }
    if (a < 1e-10f) {
        return -1;
    }
    const float b = 2.0f * (x * vx + y * vy + z * vz);
    const float discriminant = b * b - 4.0f * a * c;
    if (discriminant < 0) {
        return -1;
    }
    const float t = (-b - std::sqrt(discriminant)) / (2.0f * a);
    if (t >= 0 && t <= 1) {
        return t;
    }
    return -1;
}

void Game3D::addEffect(Vec2 pos, float z, bool playerHit, float size) {
    if (sparks.size() >= 128) {
        sparks.erase(sparks.begin());
    }
    sparks.push_back({pos, 0, playerHit, z, 0.55f, size});
}

void Game3D::clearCombo() {
    hitStreak = 0;
    multiplier = 1;
}

void Game3D::damage(float amount) {
    if (invulnerable > 0 || respawn > 0 || lives <= 0 || (rogueMode && health <= 0)) {
        return;
    }
    if (rogueMode) {
        const float reduction = std::min(0.55f, 0.09f * modulePower(ModuleType::Armour));
        health = std::max(0.0f, health - amount * (1.0f - reduction));
        regenDelay = 5.0f;
        invulnerable = 0.7f;
        if (health <= 0) {
            lives = 0;
        }
    } else {
        --lives;
        respawn = 0.7f;
        invulnerable = 1.8f;
    }
    damageFlash = 0.35f;
    clearCombo();
    addEffect(player, playerZ, true, 1.2f);
}

void Game3D::firePlayer(Weapon mode) {
    const auto axes = shipAxes();
    int count = 1;
    if (mode == Weapon::Double) {
        count = 2;
    }
    if (mode == Weapon::Triple) {
        count = 3;
    }
    FlightVector point{};
    const bool aimed = sightAim();
    if (aimed) {
        pointerTarget(point);
    }
    for (int index = 0; index < count; ++index) {
        const float spread = index - (count - 1) * 0.5f;
        Bullet shot;
        shot.id = nextId++;
        shot.salvo = shots + 1;
        // La separación de los cañones y el abanico triple se miden desde las alas.
        float nozzleOffset = 0.0f;
        if (mode == Weapon::Double) {
            nozzleOffset = spread * 0.56f;
        }
        const auto muzzle = axes.toWorld(nozzleOffset, 0.9f, 0);
        shot.pos = shot.previous = {player.x + muzzle.x, player.y + muzzle.y};
        shot.z = shot.previousZ = playerZ + muzzle.z;
        shot.kind = static_cast<int>(mode);
        if (rogueMode) {
            shot.damage += modulePower(ModuleType::Damage);
        }
        float lateral = 0.0f;
        if (mode == Weapon::Triple) {
            lateral = spread * 2.8f;
        }
        float speed = PlayerShotSpeed;
        if (mode == Weapon::Missile) {
            speed = 23.0f;
        }
        auto velocity = axes.toWorld(lateral, std::sqrt(speed * speed - lateral * lateral), 0);
        if (aimed) {
            const float dx = point.x - shot.pos.x, dy = point.y - shot.pos.y, dz = point.z - shot.z;
            const float length = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (length > 0.001f) {
                const float vx = speed * dx / length + lateral * axes.right.x;
                const float vy = speed * dy / length + lateral * axes.right.y;
                const float vz = speed * dz / length + lateral * axes.right.z;
                const float scale = speed / std::sqrt(vx * vx + vy * vy + vz * vz);
                velocity = {vx * scale, vy * scale, vz * scale};
            }
        }
        shot.velocityX = velocity.x;
        shot.velocityY = velocity.y;
        shot.velocityZ = velocity.z;
        if (mode == Weapon::Missile) {
            shot.damage = 4;
            if (rogueMode) {
                shot.damage += modulePower(ModuleType::Damage) + 2 * modulePower(ModuleType::Missile);
            }
            shot.radius = 0.24f;
            const Enemy* target = nullptr;
            if (!aimed) {
                target = aimTarget();
            }
            if (target) {
                const float dx = target->pos.x - shot.pos.x;
                const float dy = target->pos.y - shot.pos.y;
                const float dz = target->z - shot.z;
                const float travel = std::sqrt(dx * dx + dy * dy + dz * dz) / 23.0f;
                shot.velocityX = dx / travel;
                shot.velocityY = dy / travel;
                shot.velocityZ = dz / travel;
            }
        }
        bullets.push_back(shot);
    }
    ++shots;
}

namespace {
float integrateThruster(float& velocity, float target, float topSpeed, float dt) {
    // Un eje tarda 0,25 s en llegar al máximo. Al invertir el mando se suma
    // el empuje de los motores a la deceleración hasta perder la velocidad previa.
    float travel = 0;
    if (velocity * target < 0.0f) {
        const float brake = topSpeed * 10.0f;
        const float step = std::min(dt, std::abs(velocity) / brake);
        const float next = std::copysign(std::max(0.0f, std::abs(velocity) - brake * step), velocity);
        travel = (velocity + next) * 0.5f * step;
        velocity = next;
        dt -= step;
    }
    float acceleration = topSpeed * 4.0f;
    if (target == 0.0f) {
        acceleration = topSpeed * 6.0f;
    }
    const float delta = target - velocity;
    const float rampTime = std::abs(delta) / acceleration;
    const float step = std::min(dt, rampTime);
    float next = velocity + std::copysign(acceleration * step, delta);
    if (dt >= rampTime) {
        next = target;
    }
    travel += (velocity + next) * 0.5f * step + next * (dt - step);
    velocity = next;
    return travel;
}

void moveWithin(float& position, float step, float& velocity, float low, float high) {
    position = std::clamp(position + step, low, high);
    if ((position == low && velocity < 0) || (position == high && velocity > 0)) {
        velocity = 0;
    }
}

// Tanto el desplazamiento lateral como el giro necesitan contramando para frenar.
// Devuelve lo recorrido en este paso, en unidades de juego o en radianes.
float moveWithInertia(float& v, float& brakePause, float command, float topSpeed, float dt) {
    if (command == 0.0f) {
        brakePause = 0.0f;
        return v * dt;
    }
    const float initial = v;
    float travel = 0.0f;
    if (v * command < 0.0f) {
        // El freno conserva su potencia aunque haya una segunda tecla pulsada.
        const float deceleration = topSpeed / Game3D::LateralBrakeTime;
        const float stopTime = std::abs(v) / deceleration;
        const float step = std::min(dt, stopTime);
        v = v + std::copysign(deceleration * step, command);
        if (step >= stopTime) {
            v = 0.0f;
        }
        travel = 0.5f * (initial + v) * step;
        dt -= step;
        // Margen para soltar el contramando con la nave parada.
        if (v == 0.0f) {
            brakePause = Game3D::ReverseDelay;
        }
    }
    const float dwell = std::min(dt, brakePause);
    brakePause -= dwell;
    dt -= dwell;
    if (dt > 0.0f && std::abs(v) < std::abs(command) * topSpeed) {
        travel += integrateThruster(v, command * topSpeed, topSpeed, dt);
    } else {
        travel += v * dt;
    }
    return travel;
}
}

float Game3D::moveLateral(float command, float topSpeed, float dt) {
    lateralThrust = 0.0f;
    const float initial = flightVelocity.x;
    const float travel = moveWithInertia(flightVelocity.x, lateralBrakePause, command, topSpeed, dt);
    if (dt > 0.0f) {
        lateralThrust = std::clamp((flightVelocity.x - initial) / (4.0f * topSpeed * dt), -1.0f, 1.0f);
    }
    return travel;
}

void Game3D::movePlayer(const Input& input, float dt) {
    previousPlayer = player;
    previousPlayerZ = playerZ;
    fireClock = std::max(0.0f, fireClock - dt);
    specialCooldown = std::max(0.0f, specialCooldown - dt);
    if (respawn > 0) {
        respawn = std::max(0.0f, respawn - dt);
        if (respawn == 0) {
            player = previousPlayer = {0, -4};
            playerZ = previousPlayerZ = 0;
            flightVelocity = {};
            lateralBrakePause = lateralThrust = 0.0f;
            orbitVelocity = {};
            orbitBrakePause = {};
        }
        return;
    }
    invulnerable = std::max(0.0f, invulnerable - dt);
    float dx = float(input.right) - float(input.left);
    float dz = float(input.up) - float(input.down);
    const float length = std::sqrt(dx * dx + dz * dz);
    if (length > 1.0f) {
        dx /= length;
        dz /= length;
    }
    const float flightSpeed = flightSpeedLimit();
    const float right = moveLateral(dx, flightSpeed, dt);
    float rise = dz * flightSpeed * dt;
    if (rogueMode) {
        rise = integrateThruster(flightVelocity.z, dz * flightSpeed, flightSpeed, dt);
    }
    if (usesOrbit()) {
        const bool block = formationOrbit();
        const float inputLength = std::max(1.0f, std::hypot(input.orbitSteer.x, input.orbitSteer.y));
        float yaw = moveWithInertia(orbitVelocity.x, orbitBrakePause.x, input.orbitSteer.x / inputLength,
                                    OrbitTurnSpeed, dt);
        float pitch = moveWithInertia(orbitVelocity.y, orbitBrakePause.y, input.orbitSteer.y / inputLength,
                                      OrbitTurnSpeed, dt);
        // Al cambiar de eje aún podemos llevar inercia en el anterior.
        const float speed = std::hypot(orbitVelocity.x, orbitVelocity.y);
        if (speed > OrbitTurnSpeed) {
            const float scale = OrbitTurnSpeed / speed;
            orbitVelocity.x *= scale;
            orbitVelocity.y *= scale;
            yaw *= scale;
            pitch *= scale;
        }
        yaw += input.orbitYaw;
        pitch += input.orbitPitch;
        if (block) {
            moveWithin(formationOffset.x, right, flightVelocity.x, -FormationStrafeLimit,
                       FormationStrafeLimit);
            moveWithin(formationOffset.y, rise, flightVelocity.z, -FormationStrafeLimit,
                       FormationStrafeLimit);
        } else {
            yaw += right / orbit.radius;
            pitch += rise / orbit.radius;
        }
        orbit.turn(yaw, pitch);
        const float radialTarget = (int(input.retreat) - int(input.approach)) * flightSpeed;
        const float radialStep = integrateThruster(flightVelocity.y, radialTarget, flightSpeed, dt);
        if (block) {
            moveWithin(orbit.radius, radialStep, flightVelocity.y, FormationMinRadius, FormationMaxRadius);
        } else {
            moveWithin(orbit.radius, radialStep, flightVelocity.y, BossOrbit::MinRadius,
                       BossOrbit::MaxRadius);
        }
        placeOnOrbit();
    } else {
        moveWithin(player.x, right, flightVelocity.x, -PlayerLimitX, PlayerLimitX);
        moveWithin(playerZ, rise, flightVelocity.z, PlayerMinZ, PlayerMaxZ);
    }
    if (stage == Stage::Evasion) {
        return;
    }
    // Ambas armas y la mira usan el puesto de cámara después del giro y del avance.
    if (pointerAim.active && pointerAim.followsScreen) {
        pointerAim = camera3d::pointerRay(*this, pointerAim.hudPoint);
    }
    const auto active = std::count_if(bullets.begin(), bullets.end(),
                                      [](const Bullet& bullet) { return bullet.alive && bullet.ally; });
    if (active >= 48) {
        return;
    }
    if (input.fire && fireClock == 0) {
        firePlayer(weapon);
        fireClock = weaponCadence(weapon);
        if (rogueMode) {
            fireClock /= 1.0f + 0.16f * modulePower(ModuleType::FireRate);
        }
    }
    if (input.special && specialCooldown == 0) {
        firePlayer(Weapon::Missile);
        specialCooldown = 4.0f;
        if (rogueMode) {
            const float recharge = 1.0f + 0.22f * modulePower(ModuleType::Missile);
            specialCooldown = std::max(1.5f, 4.0f / recharge);
        }
    }
}

bool Game3D::fireEnemy(const Enemy& enemy, float offsetX, float offsetZ) {
    const bool isBoss = enemy.type == 2;
    FlightVector origin{enemy.pos.x, enemy.pos.y, enemy.z};
    if (!isBoss) {
        origin = enemyAim::muzzle(enemy);
    }
    FlightVector offset{offsetX, 0, offsetZ};
    if (orbitalFight()) {
        offset = orbit.axes().toWorld(offsetX, 0, offsetZ);
    }
    const float dx = player.x + offset.x - origin.x;
    const float dy = player.y + offset.y - origin.y;
    const float dz = playerZ + offset.z - origin.z;
    if (!isBoss && !enemyAim::facesTarget(enemy.forward, {dx, dy, dz})) {
        return false;
    }
    if (!isBoss && formationOrbit() && !enemyAim::clearShot(enemy, {player.x, player.y, playerZ}, enemies)) {
        return false;
    }
    const float travel = std::sqrt(dx * dx + dy * dy + dz * dz) / CombatPace(*this).shotSpeed();
    if (travel < 0.001f) {
        return false;
    }
    Bullet shot;
    shot.id = nextId++;
    shot.ally = false;
    shot.pos = shot.previous = {origin.x, origin.y};
    shot.z = shot.previousZ = origin.z;
    shot.velocityX = dx / travel;
    shot.velocityY = dy / travel;
    shot.velocityZ = dz / travel;
    shot.radius = EnemyShotRadius;
    shot.ttl = travel + 0.5f;
    bullets.push_back(shot);
    return true;
}

void Game3D::moveEnemies(float dt) {
    const CombatPace pace(*this);
    moveFormation(dt, pace.speed);
    if (orbitalFight()) {
        return; // El jefe orbital tiene su propio reloj.
    }
    updateEnemyFire(dt, pace);
    if (stage == Stage::Combat) {
        scheduleAttackLine(dt, pace.speed);
    }
}

void Game3D::moveFormation(float dt, float speedScale) {
    const bool orbitalFormation = formationOrbit();
    float launchStagger = flight::LaunchStagger;
    if (orbitalFormation) {
        launchStagger = flight::OrbitalLaunchStagger;
    }
    for (auto& enemy : enemies) {
        enemy.previous = enemy.pos;
        enemy.previousZ = enemy.z;
        enemy.velocityX = enemy.velocityY = enemy.velocityZ = 0;
        if (!enemy.alive) {
            continue;
        }
        enemy.timer += dt * speedScale;
        enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt);
        if (enemy.timer < 0) {
            continue;
        }
        const Point3 start{enemy.start.x, enemy.start.y, enemy.startZ};
        const Point3 slot{enemy.slot.x, enemy.slot.y, enemy.slotZ};
        Point3 formation = slot;
        if (enemy.type != 2 && !orbitalFormation) {
            formation = formationPosition(enemy, stageTime);
        }
        float side = 1.0f;
        if (enemy.id % 2 == 0) {
            side = -1.0f;
        }
        if (enemy.phase == EnemyPhase::Entering) {
            place(enemy, flight::bezier(start, {start.x * 0.9f, 22, start.z},
                                        {slot.x - side * 2.0f, slot.y + 5.0f, slot.z + 2.0f}, formation,
                                        enemy.timer / 2.4f));
            if (enemy.timer >= 2.4f) {
                beginPath(enemy, EnemyPhase::Formation);
            }
        } else if (enemy.type == 2) {
            float speed = 0.4f;
            if (bossHealth <= bossMaxHealth / 2) {
                speed = 0.6f;
            }
            // Integrating the phase avoids a position jump when the boss accelerates.
            bossOrbit += speed * dt * speedScale;
            if (orbitalFight()) {
                // El centro es fijo: soltar los mandos no esquiva por sí solo
                // una salva dirigida al punto que ocupaba el jugador.
                enemy.pos = enemy.slot;
                enemy.z = enemy.slotZ;
            } else {
                enemy.pos = {std::sin(bossOrbit) * 4.8f, 24.0f + std::sin(enemy.timer * 0.3f) * 2.0f};
                enemy.z = 1.1f + std::sin(enemy.timer * 0.55f) * 2.1f;
            }
            if (!orbitalFight()) {
                enemy.phase = EnemyPhase::Formation;
                if (enemyFireClock < 0.65f) {
                    enemy.phase = EnemyPhase::Warning;
                }
            }
        } else if (enemy.phase == EnemyPhase::Formation || enemy.phase == EnemyPhase::Warning) {
            place(enemy, formation);
            const float departureTime = flight::WarningSeconds + enemy.launchOrder * launchStagger;
            if (enemy.phase == EnemyPhase::Warning && enemy.timer >= departureTime) {
                const float elapsed = enemy.timer - departureTime;
                beginPath(enemy, EnemyPhase::Diving);
                enemy.timer = elapsed;
                place(enemy, flight::divePosition(attackRoute, formation, elapsed, orbitalFormation));
            }
        } else if (enemy.phase == EnemyPhase::Diving) {
            if (enemy.timer < flight::DiveSeconds) {
                place(enemy, flight::divePosition(attackRoute, start, enemy.timer, orbitalFormation));
            } else {
                // El blanco es un nudo interior de la curva. Mantener el resto del
                // paso conserva la separación entre naves incluso a distinta cadencia.
                const float elapsed = enemy.timer - flight::DiveSeconds;
                beginPath(enemy, EnemyPhase::Returning);
                enemy.timer = elapsed;
                place(enemy, flight::returnPosition(attackRoute, formation, elapsed, orbitalFormation));
            }
        } else if (enemy.phase == EnemyPhase::Returning) {
            place(enemy, flight::returnPosition(attackRoute, formation, enemy.timer, orbitalFormation));
            if (enemy.timer >= flight::ReturnSeconds) {
                beginPath(enemy, EnemyPhase::Formation);
            }
        }
        enemy.velocityX = (enemy.pos.x - enemy.previous.x) / dt;
        enemy.velocityY = (enemy.pos.y - enemy.previous.y) / dt;
        enemy.velocityZ = (enemy.z - enemy.previousZ) / dt;
        if (enemy.type != 2) {
            FlightVector heading{enemy.velocityX, enemy.velocityY, enemy.velocityZ};
            if (enemy.phase == EnemyPhase::Formation || enemy.phase == EnemyPhase::Warning) {
                heading = {0, -1, 0};
                if (orbitalFormation) {
                    heading = {player.x - enemy.pos.x, player.y - enemy.pos.y, playerZ - enemy.z};
                }
            }
            enemyAim::turnHull(enemy, dt * speedScale, heading);
        }
    }
}

void Game3D::updateEnemyFire(float dt, const CombatPace& pace) {
    // Comprobamos las líneas de tiro una vez que todas las naves ocupan
    // la posición del mismo fotograma, también la que podría tapar al líder.
    for (auto& enemy : enemies) {
        if (enemy.alive && enemy.phase == EnemyPhase::Diving && !enemy.shot && enemy.timer > 1.0f) {
            enemy.shot = fireEnemy(enemy);
        }
    }
    enemyFireClock -= dt;
    if (enemyFireClock <= 0) {
        // Un solo recorrido evita contar dos veces a la última nave de la formación.
        int attackersLeft = pace.shooters();
        const std::size_t firstAttacker = nextAttacker;
        for (std::size_t offset = 0; offset < enemies.size() && attackersLeft > 0; ++offset) {
            const std::size_t index = (firstAttacker + offset) % enemies.size();
            const auto& enemy = enemies[index];
            if (!enemy.alive || enemy.timer < 0 || enemy.phase == EnemyPhase::Entering) {
                continue;
            }
            if (enemy.type == 2) {
                fireBossVolley(enemy);
            } else {
                if (enemy.phase != EnemyPhase::Formation && enemy.phase != EnemyPhase::Warning) {
                    continue;
                }
                if (!formationOrbit() && !isFrontOfColumn(enemy, enemies)) {
                    continue;
                }
                if (!fireEnemy(enemy)) {
                    continue;
                }
            }
            nextAttacker = static_cast<int>((index + 1) % enemies.size());
            --attackersLeft;
        }
        if (rogueMode) {
            enemyFireClock = pace.volleyInterval();
        } else if (stage == Stage::Boss) {
            enemyFireClock = 1.9f;
        } else {
            enemyFireClock = 2.6f - wave * 0.3f;
        }
    }
}

void Game3D::scheduleAttackLine(float dt, float speedScale) {
    // Deja tiempo para ver cómo recuperan sus puestos antes de otro aviso.
    const bool groupInFlight = std::any_of(enemies.begin(), enemies.end(), [](const Enemy& e) {
        return e.alive && (e.phase == EnemyPhase::Warning || e.phase == EnemyPhase::Diving ||
                           e.phase == EnemyPhase::Returning);
    });
    if (groupInFlight) {
        return;
    }
    diveClock -= dt;
    if (diveClock > 0) {
        return;
    }
    launchAttackLine();
    diveClock = std::max(1.2f, 2.4f / speedScale);
}

void Game3D::launchAttackLine() {
    // En órbita la cara que tenemos delante depende de dónde se dio el aviso.
    // Sus índices quedan fijados hasta que toda la fila recupere sus puestos.
    const int group = attackWave % 3;
    const bool exitRight = group == 1 || (group == 0 && (attackWave / 3) % 2 == 1);
    const Point3 target{player.x, player.y, playerZ};
    const bool orbital = formationOrbit();
    const bool layered = orbital && flight::hasLayers(formationShape);
    Point3 viewpoint = Point3{0, -4, 0};
    if (orbital) {
        viewpoint = target;
    }
    const auto face = flight::attackFace(viewpoint, group, layered);
    auto edgeDirection = face;
    int layer = 0;
    if (face.z != 0) {
        // El máximo de ±capa da el techo o la base que aún tiene naves.
        // Dentro de esa capa sale una sola línea, la del borde que mira al piloto.
        int outermost = -flight::VolumeLayers;
        for (const auto& enemy : enemies) {
            if (enemy.alive && enemy.phase == EnemyPhase::Formation && face.index(enemy) > outermost) {
                outermost = face.index(enemy);
                layer = enemy.layer;
            }
        }
        edgeDirection = flight::horizontalFace(viewpoint);
    } else if (layered) {
        std::array<bool, flight::VolumeLayers> occupied{};
        for (const auto& enemy : enemies) {
            if (enemy.alive && enemy.phase == EnemyPhase::Formation) {
                occupied[enemy.layer] = true;
            }
        }
        int firstLayer = 0;
        if (target.z >= FormationCenter.z) {
            firstLayer = flight::VolumeLayers - 1;
        }
        // Rotamos las capas y las caras con ciclos distintos para recorrer toda la figura.
        layer = (firstLayer + attackWave + attackWave / 3) % flight::VolumeLayers;
        for (int skipped = 0; skipped < flight::VolumeLayers && !occupied[layer]; ++skipped) {
            layer = (layer + 1) % flight::VolumeLayers;
        }
    }
    int edge = -formationSide;
    std::vector<Enemy*> line;
    for (auto& enemy : enemies) {
        if (!enemy.alive || enemy.phase != EnemyPhase::Formation || enemy.layer != layer) {
            continue;
        }
        const int index = edgeDirection.index(enemy);
        if (index > edge) {
            edge = index;
            line.clear();
        }
        if (index == edge) {
            line.push_back(&enemy);
        }
    }
    if (line.empty()) {
        return;
    }
    const bool descending = flight::departureEnd(group, exitRight) > 0;
    const auto across = edgeDirection.right();
    std::sort(line.begin(), line.end(), [across, descending](const Enemy* a, const Enemy* b) {
        if (descending) {
            return across.index(*a) > across.index(*b);
        }
        return across.index(*a) < across.index(*b);
    });
    // El recorrido pertenece al grupo. Si cae la primera nave, las demás
    // siguen entrando y regresando por la misma curva con su propio reloj.
    if (orbital) {
        attackRoute = flight::makeBlockRoute(target, group, exitRight, layered, line.front()->slotZ);
    } else {
        float side = -1.0f;
        if (exitRight) {
            side = 1.0f;
        }
        const bool depthColumn = group != 0;
        attackRoute = flight::makeAttackRoute(side, target, depthColumn);
    }
    for (std::size_t index = 0; index < line.size(); ++index) {
        Enemy& enemy = *line[index];
        enemy.launchOrder = static_cast<int>(index);
        beginPath(enemy, EnemyPhase::Warning);
    }
    ++attackWave;
}

const Obstacle* Game3D::nextMeteorOpening() const {
    const Obstacle* nearest = nullptr;
    for (const auto& rock : obstacles) {
        if (rock.openingRadius > 0 && rock.pos.y > player.y + 1.0f &&
            (!nearest || rock.pos.y < nearest->pos.y)) {
            nearest = &rock;
        }
    }
    return nearest;
}

void Game3D::spawnMeteorWall() {
    auto uniform = [this](float low, float high) {
        const float fraction = static_cast<float>(randomNext(meteorRng) >> 8) / 16777216.0f;
        return low + fraction * (high - low);
    };

    // Cada hueco parte del anterior. Incluso a 6 unidades/s hay tiempo de
    // cruzar estas 3,25 unidades entre dos paredes con el motor básico.
    const Vec2 target{uniform(-4.8f, 4.8f), uniform(-1.7f, 3.0f)};
    float dx = target.x - previousOpening.x;
    const float dz = target.y - previousOpening.y;
    if (std::hypot(dx, dz) < 2.6f) {
        dx = 2.6f;
        if (previousOpening.x > 0) {
            dx = -2.6f;
        }
    }
    const float portion = std::min(1.0f, 3.25f / std::hypot(dx, dz));
    previousOpening.x += dx * portion;
    previousOpening.y += dz * portion;

    int cycle = wave - 1;
    if (rogueMode) {
        cycle = difficultyCycle(*this);
    }
    constexpr float spacing = 3.2f;
    // El borde se aproxima a 0,76 unidades del centro. La nave ocupa 0,38;
    // queda margen aunque la partida encadene muchos corredores.
    const float openingRadius = 0.76f + 0.51f / (1.0f + 0.32f * (obstacleBurst + cycle));
    const float rimRockRadius = spacing - openingRadius;
    const int firstColumn = static_cast<int>(std::floor((-PlayerLimitX - previousOpening.x) / spacing));
    const int lastColumn = static_cast<int>(std::ceil((PlayerLimitX - previousOpening.x) / spacing));
    const int firstRow = static_cast<int>(std::floor((PlayerMinZ - previousOpening.y) / spacing));
    const int lastRow = static_cast<int>(std::ceil((PlayerMaxZ - previousOpening.y) / spacing));
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = firstColumn; column <= lastColumn; ++column) {
            if (column == 0 && row == 0) {
                continue;
            }
            Obstacle rock;
            rock.id = nextId++;
            if (row == firstRow && column == firstColumn) {
                rock.openingCenter = previousOpening;
                rock.openingRadius = openingRadius;
            }
            rock.pos = rock.previous = {previousOpening.x + column * spacing, 28.0f};
            rock.z = rock.previousZ = previousOpening.y + row * spacing;
            // Los cuatro vecinos inmediatos fijan el ancho real del paso.
            const bool bordersOpening = std::abs(column) + std::abs(row) == 1;
            rock.radius = rimRockRadius;
            if (!bordersOpening) {
                rock.radius += uniform(0.0f, 0.16f);
            }
            rock.velocityY = -11.0f * (1.0f + 0.04f * std::min(cycle, 6));
            obstacles.push_back(rock);
        }
    }
    ++obstacleBurst; // Continúa contando en el siguiente sector de evasión.
}

void Game3D::moveObstacles(float dt) {
    obstacleClock -= dt;
    // Desde Y=28, hasta la última pared pasa de largo antes de salir de cabina.
    if (obstacleClock <= 0 && stageTime < stageDuration - 3.2f) {
        spawnMeteorWall();
        int cycle = wave - 1;
        if (rogueMode) {
            cycle = difficultyCycle(*this);
        }
        obstacleClock = std::max(1.45f, 1.8f / (1.0f + 0.04f * cycle));
    }
    for (auto& obstacle : obstacles) {
        obstacle.previous = obstacle.pos;
        obstacle.previousZ = obstacle.z;
        obstacle.pos.y += obstacle.velocityY * dt;
    }
}

void Game3D::resolveContacts(float dt) {
    enum class Kind { ShotEnemy, ShotPlayer, EnemyPlayer, ObstaclePlayer };
    struct Contact {
        float time;
        Kind kind;
        int first, second, id;
        float shotFraction = 0.0f; // El tramo del proyectil puede ser más corto que el paso.
    };
    std::vector<Contact> contacts;
    for (int index = 0; index < static_cast<int>(bullets.size()); ++index) {
        const auto& bullet = bullets[index];
        if (!bullet.alive) {
            continue;
        }
        // Expiring shots only see the part of the target's path during their lifetime.
        const float activeFraction = std::clamp(1.0f + std::min(0.0f, bullet.ttl) / dt, 0.0f, 1.0f);
        if (bullet.ally) {
            for (int other = 0; other < static_cast<int>(enemies.size()); ++other) {
                const auto& enemy = enemies[other];
                if (!enemy.alive || enemy.timer < 0) {
                    continue;
                }
                const Vec2 end{enemy.previous.x + (enemy.pos.x - enemy.previous.x) * activeFraction,
                               enemy.previous.y + (enemy.pos.y - enemy.previous.y) * activeFraction};
                const float endZ = enemy.previousZ + (enemy.z - enemy.previousZ) * activeFraction;
                const float hit = enemyHitTime(bullet.previous, bullet.pos, bullet.previousZ, bullet.z, enemy,
                                               end, endZ, bullet.radius);
                if (hit >= 0) {
                    contacts.push_back({hit * activeFraction, Kind::ShotEnemy, index, other, enemy.id, hit});
                }
            }
        } else if (respawn == 0) {
            const Vec2 end{previousPlayer.x + (player.x - previousPlayer.x) * activeFraction,
                           previousPlayer.y + (player.y - previousPlayer.y) * activeFraction};
            const float endZ = previousPlayerZ + (playerZ - previousPlayerZ) * activeFraction;
            const float hit =
                hitTime3D(bullet.previous, bullet.pos, bullet.previousZ, bullet.z, previousPlayer, end,
                          previousPlayerZ, endZ, PlayerRadius + bullet.radius);
            if (hit >= 0) {
                contacts.push_back({hit * activeFraction, Kind::ShotPlayer, index, -1, bullet.id});
            }
        }
    }
    if (respawn == 0) {
        for (int index = 0; index < static_cast<int>(enemies.size()); ++index) {
            const auto& enemy = enemies[index];
            if (!enemy.alive || enemy.timer < 0) {
                continue;
            }
            const float hit = enemyHitTime(previousPlayer, player, previousPlayerZ, playerZ, enemy, enemy.pos,
                                           enemy.z, PlayerRadius);
            if (hit >= 0) {
                contacts.push_back({hit, Kind::EnemyPlayer, index, -1, enemy.id});
            }
        }
        for (int index = 0; index < static_cast<int>(obstacles.size()); ++index) {
            const auto& obstacle = obstacles[index];
            if (!obstacle.alive) {
                continue;
            }
            const float hit =
                hitTime3D(obstacle.previous, obstacle.pos, obstacle.previousZ, obstacle.z, previousPlayer,
                          player, previousPlayerZ, playerZ, obstacle.radius + PlayerRadius);
            if (hit >= 0) {
                contacts.push_back({hit, Kind::ObstaclePlayer, index, -1, obstacle.id});
            }
        }
    }
    std::sort(contacts.begin(), contacts.end(), [](const Contact& first, const Contact& second) {
        if (first.time != second.time) {
            return first.time < second.time;
        }
        if (first.id != second.id) {
            return first.id < second.id;
        }
        if (first.kind != second.kind) {
            return first.kind < second.kind;
        }
        return first.first < second.first;
    });
    for (const auto& contact : contacts) {
        if (contact.kind == Kind::ShotEnemy) {
            auto& bullet = bullets[contact.first];
            auto& enemy = enemies[contact.second];
            if (!bullet.alive || !enemy.alive) {
                continue;
            }
            bullet.alive = false;
            ++hits;
            // A double/triple trigger is one attempt. Its unused pellets must
            // not cancel the reward earned by a pellet that actually hit.
            if (bullet.salvo > 0) {
                for (auto& sibling : bullets) {
                    if (sibling.ally && sibling.salvo == bullet.salvo) {
                        sibling.salvoHit = true;
                    }
                }
            }
            enemy.hp = std::max(0, enemy.hp - bullet.damage);
            enemy.hitFlash = 0.12f;
            const float t = contact.shotFraction;
            const Vec2 impact{bullet.previous.x + t * (bullet.pos.x - bullet.previous.x),
                              bullet.previous.y + t * (bullet.pos.y - bullet.previous.y)};
            const float impactZ = bullet.previousZ + t * (bullet.z - bullet.previousZ);
            float flashSize = 0.35f;
            if (enemy.hp == 0) {
                flashSize = 0.9f;
            }
            addEffect(impact, impactZ, false, flashSize);
            if (enemy.type == 2) {
                bossHealth = enemy.hp;
            }
            if (enemy.hp != 0) {
                continue;
            }
            enemy.alive = false;
            ++kills;
            ++hitStreak;
            multiplier = std::min(3, 1 + hitStreak / 3);
            int points = 100;
            if (enemy.type == 1) {
                points = 150;
            }
            if (enemy.type == 2) {
                points = 2000;
            }
            if (enemy.phase == EnemyPhase::Diving) {
                points = points * 3 / 2;
            }
            score += points * multiplier;
            bestScore = std::max(bestScore, score);
        } else if (contact.kind == Kind::ShotPlayer) {
            auto& bullet = bullets[contact.first];
            if (!bullet.alive) {
                continue;
            }
            bullet.alive = false;
            damage();
        } else if (contact.kind == Kind::EnemyPlayer) {
            auto& enemy = enemies[contact.first];
            if (!enemy.alive) {
                continue;
            }
            damage(30.0f);
            if (enemy.type != 2) {
                enemy.alive = false;
                ++kills;
                addEffect(enemy.pos, enemy.z, false, 0.9f);
            }
        } else {
            auto& obstacle = obstacles[contact.first];
            if (!obstacle.alive) {
                continue;
            }
            obstacle.alive = false;
            damage(30.0f);
            addEffect(obstacle.pos, obstacle.z, false, 1.4f);
        }
    }
}

void Game3D::update(const Input& input, float dt) {
    if (phase != Phase::Playing || !std::isfinite(dt) || dt <= 0) {
        return;
    }
    if (rogueMode && health <= 0) {
        health = 0;
        lives = 0;
        phase = Phase::Defeat;
        bullets.clear();
        return;
    }
    if (rogueMode) {
        const float waiting = regenDelay;
        regenDelay = std::max(0.0f, regenDelay - dt);
        const float activeTime = std::max(0.0f, dt - waiting);
        health = std::min(maxHealth, health + regenRate * activeTime);
    }
    time += dt;
    stageTime += dt;
    damageFlash = std::max(0.0f, damageFlash - dt);
    for (auto& effect : sparks) {
        effect.age += dt;
    }
    sparks.erase(std::remove_if(sparks.begin(), sparks.end(),
                                [](const Spark& effect) { return effect.age >= effect.duration; }),
                 sparks.end());
    if (orbitalFight()) {
        const BossOrbit beforeMove = orbit;
        moveEnemies(dt);
        movePlayer(input, dt); // Cámara, nave y cañón usan el centro de este paso.
        updateBossWave(beforeMove, dt);
    } else {
        movePlayer(input, dt);
        if (stage == Stage::Evasion) {
            moveObstacles(dt);
        } else {
            moveEnemies(dt);
        }
    }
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
    const auto finishedShot = [&](const Bullet& shot) {
        // Los límites del pasillo lateral no sirven al otro lado de la esfera.
        if (usesOrbit()) {
            return !shot.alive || shot.ttl <= 0;
        }
        return retired(shot);
    };
    for (const auto& bullet : bullets) {
        if (!bullet.ally || !bullet.alive || !finishedShot(bullet) || bullet.salvoHit) {
            continue;
        }
        const bool pending =
            bullet.salvo > 0 && std::any_of(bullets.begin(), bullets.end(), [&](const Bullet& sibling) {
                return sibling.ally && sibling.salvo == bullet.salvo && !finishedShot(sibling);
            });
        if (!pending) {
            clearCombo();
        }
    }
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(), finishedShot), bullets.end());
    obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
                                   [this](const Obstacle& obstacle) {
                                       return !obstacle.alive ||
                                              obstacle.pos.y + obstacle.radius + PlayerRadius < player.y;
                                   }),
                    obstacles.end());
    // Defeat has priority even when a final hit or stage timer expires in this step.
    if (lives == 0) {
        phase = Phase::Defeat;
    } else if (rogueMode) {
        if ((stage == Stage::Evasion && stageTime >= stageDuration) ||
            (stage != Stage::Evasion && remaining() == 0)) {
            finishSector();
        }
    } else if (stage == Stage::Evasion && stageTime >= stageDuration) {
        ++wave;
        startWave();
    } else if (stage != Stage::Evasion && remaining() == 0) {
        if (stage == Stage::Boss) {
            phase = Phase::Victory;
        } else if (wave < 3) {
            startEvasion();
        } else {
            startBoss();
        }
    }
    if (phase != Phase::Playing) {
        bullets.clear();
    }
}
}
