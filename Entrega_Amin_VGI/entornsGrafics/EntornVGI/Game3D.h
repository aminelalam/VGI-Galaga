#pragma once
#include "GameAudioSettings.h"
#include "BossOrbit.h"
#include "BossAttack.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace galaga {
struct CombatPace;
inline constexpr float EnemyHitRadius = 0.76f;
struct Vec2 {
    float x = 0, y = 0;
};
enum class Phase { Menu, Playing, Paused, Victory, Defeat, Upgrade, Hangar, Slots, ShipSelect, Settings };
inline bool isBaseScreen(Phase phase) {
    return phase == Phase::Menu || phase == Phase::ShipSelect || phase == Phase::Hangar ||
           phase == Phase::Slots || phase == Phase::Settings;
}
enum class Stage { Combat, Evasion, Boss };
enum class Difficulty { Normal, Hard };
enum class Weapon { Single, Double, Triple, Missile };
enum class ModuleType { None, Damage, FireRate, Regen, Hull, Armour, Engine, Missile };
struct ModuleSlot {
    ModuleType type = ModuleType::None;
    int tier = 0;
};
struct PlayerProfile {
    int credits = 120;
    std::uint32_t unlockedSkins = 1;
    std::array<int, 3> selectedSkins{};
    int bestLevel = 0, runs = 0, spins = 0, pity = 0;
    Difficulty difficulty = Difficulty::Normal;
    std::uint32_t rngState = 0xA17E5u;
    AudioSettings audio;
    unsigned revision = 0;

    void setAudio(AudioSettings next) {
        next.music = std::clamp(next.music, 0, 100);
        next.effects = std::clamp(next.effects, 0, 100);
        if (audio.music == next.music && audio.effects == next.effects && audio.muted == next.muted) {
            return;
        }
        audio = next;
        ++revision;
    }
};
enum class EnemyPhase { Entering, Formation, Warning, Diving, Returning };
// Dos puntos auxiliares fijan las tangentes de entrada y salida de la ruta común.
struct AttackRoute {
    static constexpr int Legs = 5;
    int stepsPerLeg = 0;
    std::array<FlightVector, Legs + 3> points{};
    FlightVector outward{}; // Normal de la cara elegida en el aviso, también para el regreso.
    // Los extremos de cada tramo comparten la misma derivada respecto al nudo.
    std::array<glm::vec3, Legs + 1> tangent{};
    std::array<float, Legs> interval{};
    std::vector<float> time; // Instantes medidos desde la puerta de salida.
    std::vector<float> rate; // Avance en el parámetro centrípeto por segundo.

    float knotTime(int knot) const { return time[knot * stepsPerLeg]; }
};
enum class FormationShape { Square, Chevron, Steps, Prism, Pyramid };
struct Input {
    bool left = false, right = false, fire = false;
    bool up = false, down = false, special = false;
    bool approach = false, retreat = false;
    float orbitYaw = 0, orbitPitch = 0; // Incrementos angulares explícitos, en radianes.
    Vec2 orbitSteer{};                  // Mando sostenido de giro y cabeceo, entre -1 y 1.
};
struct AimRay {
    FlightVector origin{}, direction{}; // World coordinates, unit direction.
    bool active = false;
    Vec2 hudPoint{};
    bool followsScreen = false;
};
struct Enemy {
    int id = 0, type = 0;
    bool alive = true, shot = false;
    EnemyPhase phase = EnemyPhase::Entering;
    Vec2 pos, previous, slot, start;
    float timer = 0;
    int row = 0, column = 0, launchOrder = 0;
    int layer = 0;
    float z = 0, previousZ = 0;
    float slotZ = 0, startZ = 0;
    float velocityX = 0, velocityY = 0, velocityZ = 0;
    FlightVector forward{0, -1, 0}; // Dirección del morro, en coordenadas del mundo.
    FlightVector hullUp{0, 0, 1};   // El techo acompaña al morro incluso en vuelo invertido.
    float radius = EnemyHitRadius, hitFlash = 0;
    int hp = 1, maxHp = 1;
};
struct Bullet {
    int id = 0;
    bool ally = true, alive = true;
    Vec2 pos, previous;
    float ttl = 3.5f;
    float z = 0, previousZ = 0, velocityZ = 0;
    float velocityX = 0, velocityY = 0;
    int kind = 0, damage = 1;
    float radius = 0.12f;
    int salvo = 0;
    bool salvoHit = false;
    float forwardSpeed() const;
};
struct Spark {
    Vec2 pos;
    float age = 0;
    bool player = false;
    float z = 0, duration = 0.55f, size = 0.75f;
};
struct Obstacle {
    int id = 0;
    bool alive = true;
    Vec2 pos, previous;
    float z = 0, previousZ = 0;
    float radius = 1.12f, velocityY = -11.0f;
    // La roca de la esquina conserva la referencia del paso para la mira de cabina.
    Vec2 openingCenter{};
    float openingRadius = 0;
};

// Fixed-step simulation in world XYZ coordinates, independent of MFC and OpenGL.
class Game3D {
  public:
    static constexpr float Step = 1.0f / 60.0f;
    static constexpr float OrbitTurnSpeed = 1.25f;    // Radianes por segundo a pleno mando.
    static constexpr float LateralBrakeTime = 0.125f; // Desde la velocidad máxima hasta el reposo.
    static constexpr float ReverseDelay = 0.14f;
    static constexpr FlightVector FormationCenter{0.0f, 20.0f, 0.0f};
    static constexpr float EnemyScale = 1.45f;
    static constexpr float BossScale = 2.3f;
    // Boss collider semiaxes: world X (wings), Y (depth), Z (height).
    static constexpr float BossHitRadius = 3.0f;
    static constexpr float BossHitDepth = 2.3f;
    static constexpr float BossHitHeight = 1.5f;
    static constexpr float EnemyHitRadius = galaga::EnemyHitRadius;
    static constexpr float AimTolerance = 1.4f;
    static constexpr float PlayerShotSpeed = 36.0f;
    static constexpr float EnemyShotSpeed = 8.0f;
    static constexpr float EnemyShotRadius = 0.17f;
    static constexpr float PlayerRadius = 0.38f;
    static constexpr float PlayerLimitX = 7.68f;
    static constexpr float PlayerMinZ = -3.2f;
    static constexpr float PlayerMaxZ = 4.6f;
    static constexpr int SkinCount = 9, SlotCost = 60;
    static constexpr int MaxModuleTier = 5;
    Phase phase = Phase::Menu;
    int menuFocus = 0, settingsFocus = 0;
    Stage stage = Stage::Combat;
    FormationShape formationShape = FormationShape::Square;
    int formationSide = 4;
    Weapon weapon = Weapon::Single;
    Vec2 player{0, -4}, previousPlayer{0, -4};
    BossOrbit orbit;
    BossWave bossWave;
    static constexpr float FormationMinRadius = 15.0f, FormationMaxRadius = 30.0f;
    // El margen abarca las esquinas del volumen desde cualquier rumbo.
    static constexpr float FormationStrafeLimit = 9.0f;
    Vec2 formationOffset{};        // Desplazamiento horizontal y vertical en el plano de tiro.
    FlightVector flightVelocity{}; // Derecha del piloto, radio hacia fuera y altura local.
    float lateralThrust = 0.0f;    // Empuje lateral aplicado, con signo hacia la aceleración.
    bool combatCockpit = false;
    bool cockpitView() const { return stage == Stage::Evasion || combatCockpit; }
    bool sightAim() const { return pointerAim.active || (combatCockpit && stage != Stage::Evasion); }
    Vec2 orbitVelocity{}; // Giro local en rad/s. Al soltar las flechas se conserva.
    bool orbitalFight() const { return rogueMode && stage == Stage::Boss && !enemies.empty(); }
    bool formationOrbit() const { return rogueMode && stage == Stage::Combat && !enemies.empty(); }
    bool usesOrbit() const { return orbitalFight() || formationOrbit(); }
    FlightAxes shipAxes() const {
        if (usesOrbit()) {
            return orbit.axes();
        }
        return FlightAxes{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    }
    float playerZ = 0, previousPlayerZ = 0;
    int lives = 3, score = 0, shots = 0, hits = 0, kills = 0;
    int selectedShip = 0, bestScore = 0, hitStreak = 0, multiplier = 1;
    int wave = 1, bossHealth = 0, bossMaxHealth = 36;
    float time = 0, stageTime = 0, stageDuration = 0;
    float invulnerable = 1.5f, respawn = 0, specialCooldown = 0;
    float damageFlash = 0;
    PlayerProfile profile;
    bool rogueMode = false;
    int level = 1;
    float health = 100, maxHealth = 100, regenDelay = 0, regenRate = 2, uiTime = 0;
    std::array<ModuleSlot, 3> equipment{};
    std::array<ModuleType, 3> offers{};
    int lastRewardCredits = 0;
    bool slotSpinning = false;
    float slotTime = 0;
    std::array<int, 3> reels{};
    int slotRewardSkin = -1, slotRewardCredits = 0;
    std::string statusMessage;
    std::uint32_t runSeed = 1;
    std::vector<Enemy> enemies;
    std::vector<Bullet> bullets;
    std::vector<Spark> sparks;
    std::vector<Obstacle> obstacles;
    void reset();
    void startRun(std::uint32_t seed);
    void selectDifficulty(Difficulty mode);
    const char* formationName() const;
    int threatCycle() const;
    void chooseUpgrade(int index);
    void skipUpgrade();
    void openHangar();
    void openSettings();
    void openSlots();
    void closePanel();
    void cycleSkin(int direction);
    void equipSkin(int skin);
    void spinSlots();
    void advanceUi(float dt);
    int currentSkin() const;
    bool skinUnlocked(int index) const;
    int modulePower(ModuleType type) const;
    float flightSpeedLimit() const {
        if (!rogueMode) {
            return 6.0f;
        }
        const float boost = 1.0f + 0.08f * modulePower(ModuleType::Engine);
        return std::min(9.5f, 6.0f * boost);
    }
    // Ranura en la que se instalaría esta mejora; -1 si no cabe o ya está al máximo.
    int moduleDestination(ModuleType type) const;
    static const char* skinName(int index);
    static const char* moduleName(ModuleType type);
    static const char* moduleDescription(ModuleType type);
    void returnToMenu();
    void selectShip(int ship);
    void selectWeapon(int index);
    void pause();
    void update(const Input& input, float dt = Step);
    int remaining() const;
    AimRay pointerAim;
    const Enemy* pointerTarget(FlightVector& point) const;
    const Enemy* aimTarget(float tolerance = AimTolerance) const;
    const Obstacle* nextMeteorOpening() const;
    static float hitTime(Vec2 a0, Vec2 a1, Vec2 b0, Vec2 b1, float radius);
    static float
    hitTime3D(Vec2 a0, Vec2 a1, float za0, float za1, Vec2 b0, Vec2 b1, float zb0, float zb1, float radius);

  private:
    float fireClock = 0, enemyFireClock = 3.0f, diveClock = 5.0f, obstacleClock = 1.0f;
    float bossOrbit = 0;
    int nextId = 100, nextAttacker = 0, obstacleBurst = 0;
    int attackWave = 0;
    AttackRoute attackRoute{};
    void chooseFormation();
    void startWave();
    void startEvasion();
    void startBoss();
    void movePlayer(const Input& input, float dt);
    void placeOnOrbit();
    void fireBossVolley(const Enemy& boss);
    void updateBossWave(const BossOrbit& beforeMove, float dt);
    void firePlayer(Weapon mode);
    bool fireEnemy(const Enemy& enemy, float offsetX = 0, float offsetZ = 0);
    void moveEnemies(float dt);
    void moveFormation(float dt, float speedScale);
    void updateEnemyFire(float dt, const CombatPace& pace);
    void scheduleAttackLine(float dt, float speedScale);
    void launchAttackLine();
    void moveObstacles(float dt);
    void spawnMeteorWall();
    Vec2 previousOpening; // Coordenadas X y Z del hueco anterior.
    std::uint32_t meteorRng = 1;
    void resolveContacts(float dt);
    void damage(float amount = 25.0f);
    void clearCombo();
    void addEffect(Vec2 pos, float z, bool playerHit, float size);
    std::uint32_t runRng = 1;
    Phase panelReturn = Phase::Menu;
    Phase hangarReturn = Phase::Menu;
    float lateralBrakePause = 0.0f;
    Vec2 orbitBrakePause{}; // Margen para soltar cada flecha tras frenar ese eje.
    float moveLateral(float command, float speed, float dt);
    void startSector();
    void finishSector();
    void updateEquipment();
};
}
