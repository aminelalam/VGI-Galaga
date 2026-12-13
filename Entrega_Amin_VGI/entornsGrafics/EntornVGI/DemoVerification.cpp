#include "pch.h"
#include "EntornVGIDoc.h"
#include "EntornVGIView.h"
#include "DemoMenuLayout.h"
#include "OffscreenContacts.h"
#include "VerificationPilot.h"
#include "RogueProfileStorage.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
// Medimos una escena fija en el FBO. La lectura de disco, el intercambio
// con el monitor y las actualizaciones de la simulación quedan fuera del reloj.
void measureFrame(galaga::Renderer3D& renderer,
                  const galaga::Game3D& game,
                  const char* scene,
                  std::ostream& report) {
    constexpr int samples = 60;
    for (int i = 0; i < 10; ++i) {
        renderer.draw(game, 1280, 720);
    }
    glFinish();
    GLint timerBits = 0;
    glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &timerBits);
    GLuint query = 0;
    if (timerBits > 0) {
        glGenQueries(1, &query);
    }
    std::array<double, samples> wall{}, gpu{};
    for (int i = 0; i < samples; ++i) {
        const auto start = std::chrono::steady_clock::now();
        if (query) {
            glBeginQuery(GL_TIME_ELAPSED, query);
        }
        renderer.draw(game, 1280, 720);
        if (query) {
            glEndQuery(GL_TIME_ELAPSED);
        }
        glFinish(); // El reloj de pared incluye la espera a que la GPU termine.
        wall[i] = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (query) {
            GLuint64 nanos = 0;
            glGetQueryObjectui64v(query, GL_QUERY_RESULT, &nanos);
            gpu[i] = static_cast<double>(nanos) / 1.e6;
        }
    }
    std::sort(wall.begin(), wall.end());
    std::sort(gpu.begin(), gpu.end());
    std::ostringstream row;
    row << std::fixed << std::setprecision(3) << "PROFILE " << scene
        << " 1280x720 MSAA=" << renderer.samplesPerPixel() << " samples=" << samples
        << " | ms median/p95 | wall=" << (wall[29] + wall[30]) * .5 << "/" << wall[56];
    if (query) {
        row << " GPU=" << (gpu[29] + gpu[30]) * .5 << "/" << gpu[56];
        glDeleteQueries(1, &query);
    } else {
        row << " GPU=unavailable";
    }
    row << " | draws mesh=" << renderer.drawCount() << " particles=" << (renderer.particleCount() ? 1 : 0)
        << " background/HUD=" << renderer.hudDrawCount() << " | particle points=" << renderer.particleCount();
    report << row.str() << '\n';
}
}

bool CEntornVGIView::VerifyDemoRendering() {
    using namespace galaga;
    const auto folder = Renderer2D::executableDirectory() / L"verification";
    std::filesystem::create_directories(folder);
    std::ofstream report(folder / L"render-report.txt");
    GLuint fbo = 0, color = 0, depth = 0;
    auto cleanup = [&] {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (fbo) {
            glDeleteFramebuffers(1, &fbo);
        }
        if (color) {
            glDeleteTextures(1, &color);
        }
        if (depth) {
            glDeleteRenderbuffers(1, &depth);
        }
        wglMakeCurrent(nullptr, nullptr);
    };
    try {
        if (!gameRendererReady) {
            throw std::runtime_error("renderer not initialized");
        }
        wglMakeCurrent(m_pDC->GetSafeHdc(), m_hRC);
        report << "OpenGL: " << glGetString(GL_VERSION) << "\nRenderer: " << glGetString(GL_RENDERER) << "\n";
        report << "Scope: final project prototype, OpenGL frames and MFC input; prepared gameplay states are "
                  "labelled.\n";
        if (!gameRenderer.verifyGpu(report)) {
            throw std::runtime_error("invalid static GPU model buffers");
        }
        const auto uploads = gameRenderer.uploadCount();
        glGenFramebuffers(1, &fbo);
        glGenTextures(1, &color);
        glGenRenderbuffers(1, &depth);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        auto target = [&](int width, int height) {
            glBindTexture(GL_TEXTURE_2D, color);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
            glBindRenderbuffer(GL_RENDERBUFFER, depth);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                throw std::runtime_error("incomplete framebuffer");
            }
        };
        target(64, 64);
        if (!gameRenderer.verifyLighting(report)) {
            throw std::runtime_error("original-skin lighting regression");
        }
        auto hash = [](const std::vector<unsigned char>& bytes) {
            unsigned long long value = 1469598103934665603ull;
            for (auto byte : bytes) {
                value = (value ^ byte) * 1099511628211ull;
            }
            return value;
        };
        const char* origin = "fixture: prepared presentation state";
        auto capture = [&](const std::string& name, int width = 1280, int height = 720, bool gallery = false,
                           float angle = 0.25f) {
            target(width, height);
            if (gallery) {
                gameRenderer.modelGallery(width, height, angle);
            } else {
                gameRenderer.draw(game, width, height);
            }
            glFinish();
            if (glGetError() != GL_NO_ERROR) {
                throw std::runtime_error("OpenGL error in " + name);
            }
            std::vector<unsigned char> data(size_t(width) * height * 4), flipped(data.size());
            glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
            for (int y = 0; y < height; ++y) {
                memcpy(flipped.data() + size_t(y) * width * 4,
                       data.data() + size_t(height - 1 - y) * width * 4, size_t(width) * 4);
            }
            for (size_t pixel = 3; pixel < flipped.size(); pixel += 4) {
                flipped[pixel] = 255;
            }
            if (!SOIL_save_image((folder / (name + ".png")).string().c_str(), SOIL_SAVE_TYPE_PNG, width,
                                 height, 4, flipped.data())) {
                throw std::runtime_error("PNG capture failed: " + name);
            }
            std::vector<float> z(size_t(width) * height);
            glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, z.data());
            const auto written = std::count_if(z.begin(), z.end(), [](float v) { return v < 0.99999f; });
            if (gallery || game.phase == Phase::Menu || game.phase == Phase::ShipSelect ||
                game.phase == Phase::Hangar || game.phase == Phase::Playing) {
                if (written < 30) {
                    throw std::runtime_error("solid geometry did not write depth: " + name);
                }
            }
            report << "PASS " << name << " " << width << "x" << height << "; " << written
                   << " depth pixels; origin=" << origin << "\n";
            return hash(data);
        };
        auto key = [&](UINT code) {
            GameKeyDown(code, 0);
            OnKeyUp(code, 1, 0);
        };
        // La demo arranca con un diseño fijo. F10 debe seguir abriendo los
        // paneles docentes, incluso al omitir la disposición guardada por MFC.
        if (GLEW_VERSION_4_6) {
            MSG toggle{};
            toggle.hwnd = GetSafeHwnd();
            toggle.wParam = VK_F10;
            auto pressF10 = [&] {
                toggle.message = WM_SYSKEYDOWN;
                PreTranslateMessage(&toggle);
                toggle.message = WM_SYSKEYUP;
                PreTranslateMessage(&toggle);
            };
            pressF10();
            if (demoMode) {
                throw std::runtime_error("F10 did not open the teaching view");
            }
            pressF10();
            if (!demoMode) {
                throw std::runtime_error("F10 did not restore the game");
            }
            report << "PASS F10 opens the teaching layout and returns to the demo\n";
        }
        auto clientPoint = [&](float x, float y) {
            CRect client;
            GetClientRect(&client);
            const auto view = ui::fitViewport(client.Width(), client.Height());
            const int top = client.Height() - view.bottom - view.height;
            return CPoint(view.left + int(x * view.width / 1280), top + int(y * view.height / 720));
        };
        auto clickHud = [&](float x, float y) {
            const CPoint point = clientPoint(x, y);
            OnLButtonDown(MK_LBUTTON, point);
            OnLButtonUp(0, point);
        };
        auto clickButton = [&](ui::Rect box) { clickHud(box.x + box.w / 2, box.y + box.h / 2); };
        AfxGetMainWnd()->SendMessage(WM_COMMAND, ID_FILE_NEW);
        int documentCount = 0;
        POSITION templates = AfxGetApp()->GetFirstDocTemplatePosition();
        while (templates) {
            auto* docTemplate = AfxGetApp()->GetNextDocTemplate(templates);
            POSITION documents = docTemplate->GetFirstDocPosition();
            while (documents) {
                docTemplate->GetNextDoc(documents);
                ++documentCount;
            }
        }
        if (documentCount != 1) {
            throw std::runtime_error("New created a second independent game profile");
        }
        report << "PASS MFC New reuses the single game document\n";
        game = Game3D{};
        ClearGameInput();
        origin = "normal menu input on a fresh profile";
        capture("00-portada");
        measureFrame(gameRenderer, game, "menu", report);
        capture("51-portada-4x3", 1024, 768);
        if (gameRenderer.samplesPerPixel() < 2) {
            throw std::runtime_error("no multisampling on the verification target");
        }
        report << "PASS multisample rendering: " << gameRenderer.samplesPerPixel() << " samples per pixel\n";
        key(VK_DOWN);
        key(VK_DOWN);
        key(VK_RETURN);
        if (game.phase != Phase::Settings) {
            throw std::runtime_error("settings keyboard navigation failed");
        }
        key(VK_LEFT);
        clickButton(ui::lessVolume(ui::Effects));
        clickButton(ui::lessVolume(ui::Effects));
        const auto track = ui::volumeTrack(ui::Music);
        const auto dragStart = clientPoint(track.x + 0.8f * track.w, track.y + track.h / 2);
        const auto dragEnd = clientPoint(track.x + 0.6f * track.w, track.y + track.h / 2);
        OnLButtonDown(MK_LBUTTON, dragStart);
        OnMouseMove(MK_LBUTTON, dragEnd);
        OnLButtonUp(0, dragEnd);
        if (game.profile.audio.music != 60 || game.profile.audio.effects != 80) {
            throw std::runtime_error("music slider drag or independent effect volume failed");
        }
        clickButton(ui::audioRow(ui::Mute));
        if (!game.profile.audio.muted) {
            throw std::runtime_error("mute click failed");
        }
        key('M');
        if (game.profile.audio.muted || game.profile.audio.music != 60 || game.profile.audio.effects != 80) {
            throw std::runtime_error("global mute lost the channel levels");
        }
        capture("00-ajustes-audio");
        clickButton(ui::audioBack);
        if (game.phase != Phase::Menu) {
            throw std::runtime_error("settings did not return to home");
        }
        clickButton(ui::homeButton(ui::Play));
        if (game.phase != Phase::ShipSelect) {
            throw std::runtime_error("Play did not open ship selection");
        }
        capture("01-final-menu");
        key(VK_LEFT);
        if (game.selectedShip != 2) {
            throw std::runtime_error("left did not wrap to Doble Motor");
        }
        key('D');
        if (game.selectedShip != 0) {
            throw std::runtime_error("D did not wrap to Flecha");
        }
        clickHud(640, 360);
        if (game.phase != Phase::ShipSelect || game.selectedShip != 1) {
            throw std::runtime_error("clicking Delta should only select the ship");
        }
        key(VK_TAB);
        key(VK_TAB);
        if (game.profile.difficulty != Difficulty::Normal) {
            throw std::runtime_error("difficulty keyboard toggle failed");
        }
        clickButton(ui::difficultyButton(1));
        clickHud(640, 573);
        if (game.phase != Phase::Playing || game.selectedShip != 1 ||
            game.profile.difficulty != Difficulty::Hard || game.level != 1 || game.formationSide != 6 ||
            game.enemies.size() < 36) {
            throw std::runtime_error("launch did not start a hard sector with Delta");
        }
        for (int tick = 0; tick < 210; ++tick) {
            game.update({});
        }
        capture("35-modo-dificil");
        key('P');
        const auto pausedTime = game.time;
        clickButton(ui::pauseSettings);
        if (game.phase != Phase::Settings) {
            throw std::runtime_error("pause settings button failed");
        }
        game.update({});
        key(VK_ESCAPE);
        if (game.phase != Phase::Paused || game.time != pausedTime) {
            throw std::runtime_error("settings advanced the paused run");
        }
        key(VK_ESCAPE);
        clickButton(ui::homeButton(ui::Hangar));
        if (game.phase != Phase::Hangar) {
            throw std::runtime_error("hangar button did not open the hangar");
        }
        clickHud(570, 203);
        if (game.selectedShip != 2) {
            throw std::runtime_error("hangar arrow did not switch ship");
        }
        clickHud(930, 262);
        if (game.currentSkin() != 0) {
            throw std::runtime_error("clicked a locked paint");
        }
        game.profile.unlockedSkins |= 1u << 1;
        clickHud(930, 262);
        if (game.currentSkin() != 1 || game.profile.selectedSkins[1] != 0) {
            throw std::runtime_error("paint click did not equip only the selected ship");
        }
        clickHud(370, 663);
        if (game.phase != Phase::Menu) {
            throw std::runtime_error("hangar back button failed");
        }
        report << "PASS title, sound settings, volume drag, mute, hard launch, pause return, hangar and ship "
                  "selection\n";
        game = Game3D{};
        ClearGameInput();
        key(VK_RETURN);
        key('2');
        if (game.selectedShip != 1) {
            throw std::runtime_error("ship selection failed");
        }
        capture("02-menu-delta");
        key('3');
        capture("03-menu-doble-motor");
        key('H');
        if (game.phase != Phase::Hangar) {
            throw std::runtime_error("hangar hotkey failed");
        }
        capture("04-hangar-original");
        const auto baseHealth = game.maxHealth;
        game.profile.unlockedSkins = (1u << Game3D::SkinCount) - 1u;
        std::vector<unsigned long long> skinHashes;
        for (int skin = 0; skin < Game3D::SkinCount; ++skin) {
            game.profile.selectedSkins[game.selectedShip] = skin;
            capture("05-skin-" + std::to_string(skin));
            std::vector<unsigned char> modelPixels(440 * 280 * 4);
            glReadPixels(150, 220, 440, 280, GL_RGBA, GL_UNSIGNED_BYTE, modelPixels.data());
            skinHashes.push_back(hash(modelPixels));
        }
        std::sort(skinHashes.begin(), skinHashes.end());
        if (std::unique(skinHashes.begin(), skinHashes.end()) != skinHashes.end()) {
            throw std::runtime_error("two skins render identically on the ship itself");
        }
        if (game.maxHealth != baseHealth) {
            throw std::runtime_error("a cosmetic skin changed gameplay stats");
        }
        report << "PASS 9 distinct ship-region skin renders; cosmetic stats unchanged\n";
        capture("06-hangar-4x3", 1024, 768);

        game = Game3D{};
        ClearGameInput();
        origin = "normal menu actions with the initial 120 game credits";
        key('T');
        if (game.phase != Phase::Slots) {
            throw std::runtime_error("slots hotkey failed");
        }
        capture("07-slots-ready");
        const int initialCredits = game.profile.credits;
        key(VK_RETURN);
        if (!game.slotSpinning ||
            game.profile.credits != initialCredits - Game3D::SlotCost + game.slotRewardCredits) {
            throw std::runtime_error("slot spin was not charged exactly once");
        }
        const int charged = game.profile.credits;
        key(VK_RETURN);
        if (game.profile.credits != charged) {
            throw std::runtime_error("double slot charge");
        }
        for (int i = 0; i < 55; ++i) {
            game.advanceUi(Game3D::Step);
        }
        capture("08-slots-spinning");
        for (int i = 0; i < 120; ++i) {
            game.advanceUi(Game3D::Step);
        }
        if (game.slotSpinning) {
            throw std::runtime_error("slot animation did not finish");
        }
        capture("09-slots-result");
        capture("10-slots-result-4x3", 1024, 768);
        key(VK_ESCAPE);
        if (game.phase != Phase::Menu) {
            throw std::runtime_error("slot panel did not close");
        }
        origin = "fixture: all skins unlocked for the visual catalogue";
        game.profile.unlockedSkins = (1u << Game3D::SkinCount) - 1u;
        key('H');
        key('E');
        capture("11-hangar-equipped");
        key(VK_ESCAPE);

        key(VK_RETURN);
        key(VK_RETURN);
        if (!game.rogueMode || game.phase != Phase::Playing) {
            throw std::runtime_error("Enter did not launch from ship selection");
        }
        game.startRun(0xA17E5u);
        game.selectWeapon(2);
        origin = "fixture: health display and regeneration on an otherwise normal run";
        game.health = 35;
        game.regenDelay = 5.0f;
        game.damageFlash = 0.2f;
        for (auto& enemy : game.enemies) {
            enemy.timer = -100.0f;
        }
        capture("12-health-damaged");
        for (int tick = 0; tick < 360; ++tick) {
            game.update({});
        }
        if (game.health <= 35 || game.health > game.maxHealth) {
            throw std::runtime_error("health did not regenerate after its delay");
        }
        capture("13-health-regenerating");
        capture("14-health-4x3", 1024, 768);
        key('P');
        const float hp = game.health, elapsed = game.time;
        for (int tick = 0; tick < 120; ++tick) {
            game.update({false, true, true});
        }
        if (game.phase != Phase::Paused || game.health != hp || game.time != elapsed) {
            throw std::runtime_error("pause changed health or gameplay");
        }
        capture("15-pause-controls");
        key('P');
        OnKillFocus(nullptr);
        if (game.phase != Phase::Paused) {
            throw std::runtime_error("focus loss did not pause");
        }
        key(VK_ESCAPE);

        game.startRun(0x51A7u);
        game.selectWeapon(2);
        origin = "natural roguelike pilot: ordinary movement, fire, weapons and draft choices";
        int lastLevel = 0, capturedUpgrades = 0;
        bool sectorCaptured = false, paceCaptured = false;
        for (int tick = 0; tick < 60 * 600 && game.level <= 12 && game.phase != Phase::Defeat; ++tick) {
            game.advanceUi(Game3D::Step);
            if (game.level != lastLevel) {
                lastLevel = game.level;
                sectorCaptured = false;
            }
            if (game.phase == Phase::Upgrade) {
                if (capturedUpgrades < 3) {
                    capture("20-upgrade-" + std::to_string(capturedUpgrades + 1));
                }
                ++capturedUpgrades;
                int choice = -1, best = -100;
                for (int option = 0; option < 3; ++option) {
                    const auto type = game.offers[option];
                    if (type == ModuleType::None) {
                        continue;
                    }
                    const int owned = game.modulePower(type);
                    const int rank = owned > 0                      ? 100 - owned
                                     : type == ModuleType::Damage   ? 60
                                     : type == ModuleType::FireRate ? 50
                                     : type == ModuleType::Regen    ? 40
                                                                    : 20;
                    if (rank > best) {
                        best = rank;
                        choice = option;
                    }
                }
                const int previousLevel = game.level;
                key(choice < 0 ? VK_RETURN : '1' + choice);
                if (game.phase != Phase::Playing || game.level != previousLevel + 1) {
                    throw std::runtime_error("MFC upgrade selection failed");
                }
                continue;
            }
            if (game.phase != Phase::Playing) {
                throw std::runtime_error("unexpected phase in natural run");
            }
            if (game.stage == Stage::Boss) {
                game.selectWeapon(1);
            } else {
                game.selectWeapon(2);
            }
            game.update(verification::pilot(game));
            if (!paceCaptured && game.level == 5 && game.stageTime > 1.65f) {
                capture("70-ritmo-segunda-vuelta");
                paceCaptured = true;
            }
            if (!sectorCaptured && game.phase == Phase::Playing && game.stageTime > 2.5f) {
                capture("21-level-" + std::to_string(game.level));
                sectorCaptured = true;
            }
        }
        report << "Natural roguelike progress: level=" << game.level << " health=" << game.health
               << " kills=" << game.kills << " credits=" << game.profile.credits
               << " drafts=" << capturedUpgrades << "\n";
        if (game.level < 13 || !paceCaptured) {
            throw std::runtime_error("ordinary-input roguelike pilot did not complete three full cycles");
        }
        report << "PASS natural roguelike: 12 sectors, three bosses, evasion and MFC upgrade choices\n";

        // Dejamos caer la última formación para que el propio juego genere los premios.
        // Así se ve la misma pantalla que alcanzaría un jugador con ese equipo.
        origin = "fixture: equipped modules at the end of a formation";
        auto finishWithEquipment = [&](int shieldLevel, int engineLevel) {
            game.startRun(0x730u);
            game.equipment = {{{ModuleType::Armour, shieldLevel},
                               {ModuleType::Damage, Game3D::MaxModuleTier},
                               {ModuleType::Engine, engineLevel}}};
            for (auto& enemy : game.enemies) {
                enemy.alive = false;
            }
            game.update({});
            if (game.phase != Phase::Upgrade) {
                throw std::runtime_error("fixture did not reach upgrade screen");
            }
        };
        finishWithEquipment(2, 4);
        if (game.offers[1] == ModuleType::None || game.offers[2] != ModuleType::None) {
            throw std::runtime_error("expected two available upgrades");
        }
        capture("22-two-equipped-offers");
        const int keptLevel = game.level, keptCredits = game.profile.credits;
        const float keptHealth = game.health;
        const auto keptEquipment = game.equipment;
        key(VK_SPACE);
        if (game.phase != Phase::Playing || game.level != keptLevel + 1 ||
            game.profile.credits != keptCredits || game.health != keptHealth) {
            throw std::runtime_error("Space did not preserve equipment and continue");
        }
        for (int slot = 0; slot < 3; ++slot) {
            if (game.equipment[slot].type != keptEquipment[slot].type ||
                game.equipment[slot].tier != keptEquipment[slot].tier) {
                throw std::runtime_error("Space replaced an equipped module");
            }
        }
        report << "PASS MFC draft Space: preserves health, credits and three equipment slots\n";

        finishWithEquipment(Game3D::MaxModuleTier - 1, Game3D::MaxModuleTier);
        if (game.offers[0] != ModuleType::Armour || game.offers[1] != ModuleType::None) {
            throw std::runtime_error("only the installed shield should be offered");
        }
        capture("23-last-shield-upgrade");
        key('3');
        key('X');
        if (game.phase != Phase::Upgrade || game.equipment[0].tier != Game3D::MaxModuleTier - 1) {
            throw std::runtime_error("an unavailable shortcut altered the loadout");
        }
        const auto card = ui::upgradeCard(0, 1);
        clickHud(card.x + card.w / 2, card.y + card.h / 2);
        if (game.phase != Phase::Playing || game.equipment[0].type != ModuleType::Armour ||
            game.equipment[0].tier != Game3D::MaxModuleTier || game.equipment[1].type != ModuleType::Damage ||
            game.equipment[2].type != ModuleType::Engine) {
            throw std::runtime_error("click did not upgrade the shield in its original slot");
        }

        finishWithEquipment(Game3D::MaxModuleTier, Game3D::MaxModuleTier);
        if (std::any_of(game.offers.begin(), game.offers.end(),
                        [](ModuleType type) { return type != ModuleType::None; })) {
            throw std::runtime_error("maxed equipment still offers a card");
        }
        capture("24-maxed-equipment");
        clickHud(card.x + card.w / 2, card.y + card.h / 2);
        if (game.phase != Phase::Upgrade) {
            throw std::runtime_error("click selected an invisible card");
        }
        const int currentLevel = game.level;
        key(VK_RETURN);
        if (game.phase != Phase::Playing || game.level != currentLevel + 1) {
            throw std::runtime_error("Enter did not continue with maxed equipment");
        }
        report << "PASS permanent slots: two, one and zero visible choices; shield stays fitted; Enter "
                  "continues\n";

        origin = "ordinary-input combat after starting a fresh run";
        game.startRun(0xAAu);
        game.selectWeapon(2);
        for (int i = 0; i < 200; ++i) {
            game.update(verification::pilot(game));
            game.advanceUi(Game3D::Step);
        }
        capture("30-final-combat");
        capture("31-final-combat-4x3", 1024, 768);
        origin = "fixture: original model geometry gallery";
        capture("32-original-geometry", 1280, 720, true, 0.3f);
        capture("33-original-geometry-side", 1280, 720, true, 1.1f);

        const auto profileTest = folder / L"profile-test.v1";
        game.profile.credits = 345;
        game.profile.unlockedSkins |= 3;
        game.profile.selectedSkins[0] = 1;
        game.profile.bestLevel = 12;
        game.bestScore = 9876;
        Game3D settingsProfile = game;
        settingsProfile.profile.setAudio({20, 80, true});
        settingsProfile.profile.difficulty = Difficulty::Hard;
        if (!saveRogueProfile(settingsProfile, profileTest)) {
            throw std::runtime_error("profile save failed");
        }
        Game3D loaded;
        if (!loadRogueProfile(loaded, profileTest) || loaded.profile.credits != 345 ||
            loaded.profile.selectedSkins[0] != 1 || loaded.profile.bestLevel != 12 ||
            loaded.bestScore != 9876) {
            throw std::runtime_error("profile roundtrip failed");
        }
        const auto& restored = loaded.profile.audio;
        if (restored.music != 20 || restored.effects != 80 || !restored.muted ||
            loaded.profile.difficulty != Difficulty::Hard) {
            throw std::runtime_error("settings did not survive a restart");
        }

        // Reproduce el archivo de la demo anterior con créditos y una pintura ganada.
        const std::string legacyPayload = "543 3 9 10 2 1 111 6543 1 0 0";
        {
            std::ofstream legacy(profileTest, std::ios::binary | std::ios::trunc);
            legacy << "GALAGA_ROGUE_PROFILE_1\n"
                   << legacyPayload << '\n'
                   << profileChecksum(legacyPayload) << '\n';
        }
        if (!loadRogueProfile(loaded, profileTest) || loaded.profile.credits != 543 ||
            loaded.profile.selectedSkins[0] != 1 || loaded.bestScore != 6543 || restored.music != 100 ||
            restored.effects != 100 || restored.muted || loaded.profile.difficulty != Difficulty::Normal) {
            throw std::runtime_error("legacy profile lost progress or received incorrect defaults");
        }
        report << "PASS independent volume levels, mute and difficulty survive restart; prior profiles keep "
                  "progress\n";
        {
            std::ofstream corrupt(profileTest, std::ios::binary | std::ios::trunc);
            corrupt << "corrupt data";
        }
        Game3D clean;
        if (loadRogueProfile(clean, profileTest) || clean.profile.credits != 120) {
            throw std::runtime_error("corrupt profile changed default state");
        }
        report
            << "PASS profile persistence roundtrip and corrupt-save fallback; production profile untouched\n";

        // La semilla y el sector determinan la figura. Las fotografiamos a la
        // misma distancia, una vez que la última nave llega a su puesto.
        origin = "sector entry fixture, full formation before its first dive";
        game = Game3D{};
        auto captureFormation = [&](unsigned seed, FormationShape expected, int count, const char* filename,
                                    int sector = 1) {
            game.startRun(seed);
            if (sector > 1) {
                game.level = sector - 1;
                game.phase = Phase::Upgrade;
                game.skipUpgrade();
            }
            for (int tick = 0; tick < 235; ++tick) {
                Input turn;
                // La diagonal separa en la imagen las tres capas de la figura.
                if (expected == FormationShape::Prism || expected == FormationShape::Pyramid) {
                    if (tick < 25) {
                        turn.orbitSteer.x = 1.0f;
                    } else if (tick < 35) {
                        turn.orbitSteer.x = -1.0f;
                    }
                }
                game.update(turn);
            }
            if (game.level != sector || game.formationShape != expected || game.remaining() != count) {
                throw std::runtime_error(std::string("unexpected formation in ") + filename);
            }
            capture(filename);
        };
        game.profile.difficulty = Difficulty::Hard;
        captureFormation(8, FormationShape::Pyramid, 52, "62-piramide-dificil");
        measureFrame(gameRenderer, game, "pyramid-52", report);
        game.profile.difficulty = Difficulty::Normal;
        captureFormation(1, FormationShape::Chevron, 25, "44-formacion-cuna", 6);
        captureFormation(1, FormationShape::Steps, 25, "45-formacion-escalera", 9);
        captureFormation(2, FormationShape::Prism, 36, "60-prisma");
        captureFormation(8, FormationShape::Pyramid, 34, "61-piramide");
        captureFormation(1, FormationShape::Square, 25, "47-formacion-cuadrada");
        measureFrame(gameRenderer, game, "square-25", report);

        const Game3D frontBlock = game;
        // Las pulsaciones pasan por el mismo lector de teclado que usa la ventana.
        auto holdOrbit = [&](UINT keyCode, int ticks, bool withShift = false) {
            if (withShift) {
                GameKeyDown(VK_SHIFT, 0);
            }
            GameKeyDown(keyCode, 0);
            for (int tick = 0; tick < ticks; ++tick) {
                game.update(ReadGameInput());
            }
            OnKeyUp(keyCode, 1, 0);
            if (withShift) {
                OnKeyUp(VK_SHIFT, 1, 0);
            }
        };
        const auto finishEntry = [&] {
            for (int tick = 0; tick < 220 && game.stageTime < 3.65f; ++tick) {
                game.update({});
            }
            if (game.stageTime < 3.65f) {
                throw std::runtime_error("formation entry stalled");
            }
        };
        const auto captureOrbit = [&](const char* filename) {
            capture(filename);
            if (!gameRenderer.orbitInFrame(game)) {
                throw std::runtime_error(std::string("pilot or block outside camera frame: ") + filename);
            }
        };
        // A radio 30 se ven la puerta y los dos tramos de ida en la misma captura.
        origin = "seed 2 prism, retreat to radius 30, first row warning, pilot stationary";
        game.startRun(2);
        for (int tick = 0; tick < 300; ++tick) {
            Input input;
            input.retreat = tick < 96;
            // Dos pulsaciones con su frenado dejan a la vista las tres capas.
            if (tick < 10) {
                input.orbitSteer.x = 1.0f;
            } else if (tick < 19) {
                input.orbitSteer.x = -1.0f;
            }
            if (tick >= 60 && tick < 90) {
                input.orbitSteer.y = 1.0f;
            } else if (tick >= 90 && tick < 99) {
                input.orbitSteer.y = -1.0f;
            }
            game.update(input);
        }
        const int marked = std::count_if(game.enemies.begin(), game.enemies.end(), [](const Enemy& ship) {
            return ship.phase == EnemyPhase::Warning && ship.row == 0 && ship.layer == 2;
        });
        if (game.formationShape != FormationShape::Prism || marked != 5 ||
            game.orbit.radius != Game3D::FormationMaxRadius ||
            game.orbitVelocity.x != 0 || game.orbitVelocity.y != 0) {
            throw std::runtime_error("first prism attack is not ready");
        }
        captureOrbit("71-prisma-primera-fila");

        // Para fijar una vista hay que frenar en sentido contrario, como en la partida.
        const auto brakeOrbit = [&](UINT opposite) {
            holdOrbit(opposite, 10);
            game.update({});
            if (std::hypot(game.orbitVelocity.x, game.orbitVelocity.y) > 0.0001f) {
                throw std::runtime_error("counter-steering did not stop the camera");
            }
        };
        origin = "one pyramid during a complete keyboard orbit, starting before the first dive";
        game.startRun(8);
        holdOrbit(VK_RIGHT, 25);
        brakeOrbit(VK_LEFT);
        for (int tick = 0; tick < 48; ++tick) {
            game.update({});
        }
        const auto initialUp = game.shipAxes().up;
        holdOrbit('W', 155, true);
        brakeOrbit(VK_DOWN);
        if (game.shipAxes().up.z > -0.8f) {
            throw std::runtime_error("camera did not invert with Shift+W");
        }
        captureOrbit("58-vuelo-invertido");
        holdOrbit('W', 154, true);
        brakeOrbit(VK_DOWN);
        for (int tick = 0; tick < 12; ++tick) {
            game.update({});
        }
        const auto returnedUp = game.shipAxes().up;
        if (std::hypot(returnedUp.x - initialUp.x, returnedUp.y - initialUp.y, returnedUp.z - initialUp.z) >
            0.035f) {
            throw std::runtime_error("complete vertical keyboard orbit did not restore the camera");
        }
        report << "PASS full pitch orbit: Shift+W crosses both poles and recovers the starting orientation\n";

        // Repetimos la semilla para ver cada lado antes de la primera salida.
        origin = "one stationary square, observed from different sides with the keyboard";
        game.startRun(1);
        holdOrbit(VK_RIGHT, 31);
        brakeOrbit(VK_LEFT);
        holdOrbit(VK_UP, 12);
        brakeOrbit(VK_DOWN);
        finishEntry();
        captureOrbit("57-bloque-en-perspectiva");
        game.startRun(1);
        holdOrbit(VK_RIGHT, 79);
        brakeOrbit(VK_LEFT);
        finishEntry();
        captureOrbit("54-bloque-lateral");
        const auto beforeTurn = game.enemies.front().forward;
        holdOrbit(VK_RIGHT, 79);
        brakeOrbit(VK_LEFT);
        captureOrbit("55-bloque-retaguardia");
        const auto& turned = game.enemies.front();
        if (game.player.y <= Game3D::FormationCenter.y || turned.forward.y <= 0.55f ||
            turned.forward.y - beforeTurn.y < 0.3f) {
            throw std::runtime_error("enemy hull did not turn towards the pilot behind the block");
        }
        for (std::size_t i = 0; i < game.enemies.size(); ++i) {
            const auto& front = frontBlock.enemies[i];
            const auto& rear = game.enemies[i];
            if (front.pos.x != rear.pos.x || front.pos.y != rear.pos.y || front.z != rear.z) {
                throw std::runtime_error("orbiting moved a ship out of its matrix cell");
            }
        }
        report << "PASS formation orbit: same 25 world positions, native side and rear views, independent "
                  "hull rotation\n";
        game.startRun(1);

        // Nivelamos la vista al entrar y señalamos un blindado descentrado
        // desde la retaguardia. El puntero no tiene que desplazar al piloto.
        holdOrbit(VK_DOWN, 23);
        brakeOrbit(VK_UP);
        holdOrbit('D', 155, true);
        brakeOrbit(VK_LEFT);
        finishEntry();
        const auto rearTarget = std::find_if(game.enemies.begin(), game.enemies.end(), [&](const Enemy& e) {
            return e.row == game.formationSide - 1 && e.column == game.formationSide / 2 + 1;
        });
        if (rearTarget == game.enemies.end()) {
            throw std::runtime_error("missing rear matrix cell");
        }
        const int rearId = rearTarget->id, initialHull = rearTarget->hp;
        const auto aim =
            gameRenderer.projectToHud(game, {rearTarget->pos.x, rearTarget->pos.y, rearTarget->z});
        if (std::abs(aim.x - 640.0f) < 30.0f) {
            throw std::runtime_error("expected off-centre aim test");
        }
        const auto targetPixel = clientPoint(aim.x, aim.y);
        OnMouseMove(0, targetPixel);
        game.update(ReadGameInput());
        FlightVector hitPoint{};
        const auto* picked = game.pointerTarget(hitPoint);
        if (!picked || picked->id != rearId) {
            throw std::runtime_error("cursor did not pick the visible rear armour");
        }
        captureOrbit("59-mira-raton");
        // Un clic que empieza y termina entre dos ticks también debe disparar.
        OnLButtonDown(MK_LBUTTON, targetPixel);
        OnLButtonUp(0, targetPixel);
        // El jugador ya puede estar señalando otra cosa al llegar el próximo tick.
        OnMouseMove(0, clientPoint(1040.0f, 215.0f));
        for (int tick = 0; tick < 60 && rearTarget->hp == initialHull; ++tick) {
            game.update(ReadGameInput());
        }
        if (rearTarget->hp == initialHull ||
            std::any_of(game.enemies.begin(), game.enemies.end(),
                        [&](const Enemy& e) { return e.id != rearId && e.hp != e.maxHp; })) {
            throw std::runtime_error("manual rear click did not hit the first hull in the line");
        }
        origin = "one off-centre rear shot with native mouse movement and a short left click";
        captureOrbit("56-disparo-trasero");
        // Apuntar al vacío tampoco debe desviar la bala hacia el enemigo más próximo.
        const auto emptyPixel = clientPoint(1040.0f, 215.0f);
        OnMouseMove(0, emptyPixel);
        game.update(ReadGameInput());
        if (!game.pointerAim.active || game.pointerTarget(hitPoint)) {
            throw std::runtime_error("empty cursor selected an enemy");
        }
        const auto position = game.player;
        const auto height = game.playerZ;
        const auto nose = game.shipAxes().forward;
        OnRButtonDown(MK_RBUTTON, emptyPixel);
        OnMouseMove(MK_RBUTTON, targetPixel);
        const auto mouseOnly = ReadGameInput();
        if (mouseOnly.fire || !game.pointerAim.active || mouseOnly.orbitSteer.x != 0.0f ||
            mouseOnly.orbitSteer.y != 0.0f) {
            throw std::runtime_error("right mouse drag changed flight controls");
        }
        game.update(mouseOnly);
        OnRButtonUp(0, targetPixel);
        const auto afterMouse = game.shipAxes().forward;
        if (game.player.x != position.x || game.player.y != position.y || game.playerZ != height ||
            afterMouse.x != nose.x || afterMouse.y != nose.y || afterMouse.z != nose.z) {
            throw std::runtime_error("aiming alone moved the ship or camera");
        }

        OnLButtonDown(MK_LBUTTON, targetPixel);
        GameKeyDown('A', 0);
        const auto strafe = ReadGameInput();
        if (!strafe.fire || !strafe.left || strafe.orbitSteer.x != 0.0f || !game.pointerAim.active) {
            throw std::runtime_error("held mouse fire and keyboard strafe are not independent");
        }
        const auto pixel = game.pointerAim.hudPoint;
        for (int tick = 0; tick < 10; ++tick) {
            game.update(ReadGameInput());
        }
        if (game.formationOffset.x >= -0.01f || game.pointerAim.hudPoint.x != pixel.x ||
            game.pointerAim.hudPoint.y != pixel.y) {
            throw std::runtime_error("keyboard strafe displaced the cursor");
        }
        GameKeyDown(VK_SHIFT, 0);
        const auto turn = ReadGameInput();
        if (!turn.fire || turn.left || turn.orbitSteer.x >= 0.0f || !game.pointerAim.active) {
            throw std::runtime_error("Shift+A failed to orbit while holding fire");
        }
        game.update(turn);
        OnKeyUp(VK_SHIFT, 1, 0);
        OnKeyUp('A', 1, 0);
        OnLButtonUp(0, targetPixel);
        report << "PASS independent controls: mouse aim and right drag preserve pose; A strafes and Shift+A "
                  "orbits while firing\n";
        report << "PASS native mouse aim: off-centre ray, short click hits the first rear hull; empty space "
                  "stays unlocked\n";
        ClearGameInput();
        game = frontBlock;

        // Seguimos una sola partida. Moverse después del aviso deja pasar el
        // convoy entero y permite fotografiar los dos flancos de esa matriz.
        origin = "one ordinary square wave; player dodges the three attack lines without firing";
        bool edgeCaptured = false;
        const char* dives[]{"37-picados-en-fila", "48-flanco-derecho", "49-flanco-izquierdo"};
        // En el ataque frontal se ven las naves juntas justo después de que
        // la primera rebase al piloto. En los flancos se ven durante la salida.
        const EnemyPhase capturePhase[]{EnemyPhase::Returning, EnemyPhase::Diving, EnemyPhase::Diving};
        const float captureTime[]{0.37f, 2.65f, 1.08f};
        for (int group = 0; group < 3; ++group) {
            bool warned = false, dived = false, returned = false;
            bool regrouped = false;
            for (int tick = 0; tick < 60 * 22 && game.phase == Phase::Playing && !regrouped; ++tick) {
                // Un óvalo suave deja pasar a la escuadra sin disparar.
                // El piloto solo pulsa los mismos cuatro mandos de la partida.
                const auto axes = game.shipAxes();
                const auto center = Game3D::FormationCenter;
                const FlightVector relative{game.player.x - center.x, game.player.y - center.y,
                                            game.playerZ - center.z};
                const auto offset = [&](FlightVector axis) {
                    return relative.x * axis.x + relative.y * axis.y + relative.z * axis.z;
                };
                // A 0,4 rad/s el piloto chocaba con la primera fila antes de verla regresar.
                constexpr float dodgeRate = 0.5f;
                const float targetX = 4.5f * std::sin(game.time * dodgeRate);
                const float targetZ = 2.0f * std::cos(game.time * dodgeRate);
                Input steer;
                steer.left = offset(axes.right) > targetX + 0.08f;
                steer.right = offset(axes.right) < targetX - 0.08f;
                steer.down = offset(axes.up) > targetZ + 0.08f;
                steer.up = offset(axes.up) < targetZ - 0.08f;
                game.update(steer);
                if (!edgeCaptured) {
                    const auto marks = offscreenContacts(game, camera3d::scene(game));
                    if (marks.front().attacking) {
                        capture("63-aviso-fuera-de-campo");
                        edgeCaptured = true;
                    }
                }
                const auto leader =
                    std::find_if(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                        return e.alive && e.launchOrder == 0 &&
                               (e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Returning);
                    });
                const auto warning =
                    std::count_if(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                        return e.alive && e.phase == EnemyPhase::Warning && e.timer >= 0.18f;
                    });
                if (warning == game.formationSide && !warned) {
                    for (const auto& e : game.enemies) {
                        if (e.phase != EnemyPhase::Warning) {
                            continue;
                        }
                        const bool expected =
                            group == 0 ? e.row == 0 : e.column == (group == 1 ? game.formationSide - 1 : 0);
                        if (!expected) {
                            throw std::runtime_error("unexpected attacking edge of the square");
                        }
                    }
                    if (group == 0) {
                        capture("36-aviso-vanguardia");
                    }
                    warned = true;
                }
                if (leader != game.enemies.end() && leader->phase == capturePhase[group] &&
                    leader->timer >= captureTime[group] && !dived) {
                    capture(dives[group]);
                    dived = true;
                }
                if (leader != game.enemies.end() && leader->phase == EnemyPhase::Returning &&
                    leader->timer >= 1.94f && !returned) {
                    if (group == 0) {
                        capture("50-regreso-batallon");
                    }
                    returned = true;
                }
                regrouped = warned && dived && returned &&
                            std::all_of(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                                return e.alive && e.phase == EnemyPhase::Formation;
                            });
            }
            if (!regrouped) {
                throw std::runtime_error("attack train failed to regroup in ordinary play");
            }
        }
        if (!edgeCaptured) {
            throw std::runtime_error("no offscreen dive warning during formation flight");
        }
        report << "PASS a live formation attack triggered an edge warning during ordinary flight\n";
        report << "PASS filled square: lower row and both depth flanks dive, turn and dock in one run\n";

        origin = "sector entry fixture; ordinary flight inside the meteor corridor";
        game.level = 2;
        game.phase = Phase::Upgrade;
        game.skipUpgrade();
        int wallCount = 0, lastWall = -1;
        bool earlyWall = false, lateWall = false;
        for (int i = 0; i < 60 * 10 && game.phase == Phase::Playing; ++i) {
            game.update(verification::pilot(game));
            const auto* gate = game.nextMeteorOpening();
            if (!gate) {
                continue;
            }
            if (lastWall != gate->id) {
                ++wallCount;
                lastWall = gate->id;
            }
            // Un mismo plano de cámara permite comparar el tamaño real de ambos pasos.
            if (gate->pos.y - game.player.y > 14.0f) {
                continue;
            }
            if (wallCount == 1 && !earlyWall) {
                capture("38-paso-inicial");
                earlyWall = true;
            }
            if (wallCount == 4 && !lateWall) {
                capture("39-paso-estrecho");
                lateWall = true;
            }
        }
        if (!earlyWall || !lateWall) {
            throw std::runtime_error("meteor wall comparison was incomplete");
        }
        origin = "sector four entry fixture; camera driven through native keyboard input";
        game.level = 3;
        game.phase = Phase::Upgrade;
        game.skipUpgrade();
        const auto bossEntry = game;
        origin = "sector four entry, same camera before and at the end of wing deployment";
        capture("68-alas-reposo");
        for (int i = 0; i < 90; ++i) {
            game.update({});
        }
        if (game.bossWave.phase != BossWavePhase::Warning) {
            throw std::runtime_error("missing boss warning");
        }
        capture("69-alas-carga");
        game = bossEntry;
        origin = "sector four entry fixture; camera driven through native keyboard input";
        for (int i = 0; i < 40; ++i) {
            game.update({});
        }
        capture("41-jefe-frontal");
        if (!gameRenderer.orbitInFrame(game)) {
            throw std::runtime_error("boss or ship outside front view");
        }
        game = bossEntry;
        holdOrbit(VK_RIGHT, 52);
        brakeOrbit(VK_LEFT);
        holdOrbit('W', 14, true);
        capture("42-jefe-lateral");
        if (!gameRenderer.orbitInFrame(game) || game.bossWave.phase != BossWavePhase::Warning) {
            throw std::runtime_error("boss warning not centered after keyboard orbit");
        }
        brakeOrbit(VK_DOWN);
        GameKeyDown('R', 0);
        GameKeyDown(VK_SPACE, 0);
        for (int i = 0; i < 30; ++i) {
            game.update(ReadGameInput());
        }
        OnKeyUp('R', 1, 0);
        OnKeyUp(VK_SPACE, 1, 0);
        if (game.orbit.radius >= 15 || game.bossHealth >= game.bossMaxHealth) {
            throw std::runtime_error("orbital view, thrust or fire failed from the side");
        }
        report << "PASS MFC keyboard orbit, fixed radius, approach and lateral hit with boss centered\n";
        origin = "sector four fixture; two global attacks with ordinary orbit controls";
        bool beltSeen = false, capsSeen = false;
        for (int tick = 0; tick < 60 * 20 && !capsSeen; ++tick) {
            Input evade;
            evade.right = true;
            const bool belt = game.bossWave.pattern == BossWavePattern::EquatorialBelt;
            evade.up = belt && game.orbit.elevation < 0.62f;
            evade.down = !belt && game.orbit.elevation > 0.05f;
            game.update(evade);
            if (game.bossWave.phase != BossWavePhase::Expanding || game.bossWave.radius < 8.5f) {
                continue;
            }
            if (belt && !beltSeen) {
                capture("43-jefe-ataque-global");
                measureFrame(gameRenderer, game, "orbital-wave", report);
                beltSeen = true;
            }
            if (!belt && !capsSeen) {
                capture("46-jefe-descarga-polar");
                capsSeen = true;
            }
        }
        if (!beltSeen || !capsSeen) {
            throw std::runtime_error("boss did not show both global patterns");
        }
        report << "PASS orbital boss alternates aimed salvos and two all-azimuth attacks\n";

        // El mismo frente llega al mismo radio en las dos partidas. Solo
        // cambia la altura del piloto y, con ella, lo que debe indicar el visor.
        for (bool climb : {false, true}) {
            game.startRun(51);
            game.level = 3;
            game.phase = Phase::Upgrade;
            game.skipUpgrade();
            bool atPilot = false;
            for (int tick = 0; tick < 60 * 8 && !atPilot; ++tick) {
                Input stick;
                stick.up = climb && game.orbit.elevation < 0.65f;
                game.update(stick);
                const auto& wave = game.bossWave;
                if (wave.phase != BossWavePhase::Expanding ||
                    std::abs(wave.radius - game.orbit.radius) > 0.20f) {
                    continue;
                }
                const bool inBand =
                    wave.dangerous(game.orbit.elevation, game.orbit.radius, Game3D::PlayerRadius);
                if (inBand == climb || wave.touched != inBand || (game.health < game.maxHealth) != inBand) {
                    throw std::runtime_error("orbital scanner and first wave contact disagree");
                }
                origin = "same equatorial wave crossing the pilot radius; ordinary vertical controls";
                capture(climb ? "53-onda-paso-seguro" : "52-onda-contacto");
                atPilot = true;
            }
            if (!atPilot) {
                throw std::runtime_error("equatorial front never reached pilot radius");
            }
        }
        report << "PASS orbital scanner: same radius, hull hit inside and clear passage above the equatorial "
                  "belt\n";

        origin = "formation flight: native lateral thrust, coast and counter-thrust";
        ClearGameInput();
        game = frontBlock;
        GameKeyDown('D', 0);
        for (int tick = 0; tick < 8; ++tick) {
            game.update(ReadGameInput());
        }
        if (game.lateralThrust <= 0.0f) {
            throw std::runtime_error("starboard movement had no port thrust");
        }
        capture("64-propulsor-lateral");
        key('C');
        if (!game.combatCockpit) {
            throw std::runtime_error("cockpit shortcut failed");
        }
        origin = "cockpit while D accelerates the ship right; illuminated port panel";
        capture("66-cabina-empuje");
        OnKeyUp('D', 1, 0);
        const float coastSpeed = game.flightVelocity.x, startX = game.formationOffset.x;
        for (int tick = 0; tick < 18; ++tick) {
            game.update(ReadGameInput());
        }
        if (game.lateralThrust != 0.0f || game.flightVelocity.x != coastSpeed ||
            game.formationOffset.x <= startX) {
            throw std::runtime_error("releasing thrust lost lateral drift");
        }
        GameKeyDown('A', 0);
        game.update(ReadGameInput());
        if (game.lateralThrust >= 0.0f || game.flightVelocity.x <= 0.0f ||
            game.flightVelocity.x >= coastSpeed) {
            throw std::runtime_error("braking did not activate starboard thrust during rightward drift");
        }
        origin = "cockpit while A brakes rightward drift; illuminated starboard panel";
        capture("67-cabina-frenada");
        for (int tick = 0; tick < 30 && game.flightVelocity.x > 0.0f; ++tick) {
            game.update(ReadGameInput());
        }
        OnKeyUp('A', 1, 0);
        game.update(ReadGameInput());
        if (game.flightVelocity.x != 0.0f) {
            throw std::runtime_error("counter-thrust failed to stop lateral drift");
        }

        origin = "cockpit selected with C; real mouse reticle and local radar in formation combat";
        const auto& contact = game.enemies[game.formationSide / 2 + 1];
        const auto hudPoint = gameRenderer.projectToHud(game, {contact.pos.x, contact.pos.y, contact.z});
        const auto mouse = clientPoint(hudPoint.x, hudPoint.y);
        OnMouseMove(0, mouse);
        FlightVector lockPoint{};
        const auto* lock = game.pointerTarget(lockPoint);
        if (!lock) {
            throw std::runtime_error("cockpit reticle lost visible contact");
        }
        const int cockpitContactId = lock->id, cockpitContactHp = lock->hp;
        capture("65-cabina-radar");
        const auto& other = game.enemies.front();
        const auto otherHud = gameRenderer.projectToHud(game, {other.pos.x, other.pos.y, other.z});
        OnMouseMove(0, clientPoint(otherHud.x, otherHud.y));
        const auto* otherLock = game.pointerTarget(lockPoint);
        if (!otherLock || otherLock == lock) {
            throw std::runtime_error("reticle did not switch radar contact");
        }
        capture("cabina-radar-otro-contacto");
        OnMouseMove(0, clientPoint(240, 160));
        if (game.pointerTarget(lockPoint)) {
            throw std::runtime_error("empty cockpit sight kept a radar target");
        }
        capture("cabina-radar-libre");
        OnMouseMove(0, mouse);
        OnLButtonDown(MK_LBUTTON, mouse);
        OnLButtonUp(0, mouse);
        for (int tick = 0; tick < 90 && lock->hp == cockpitContactHp; ++tick) {
            game.update(ReadGameInput());
        }
        if (lock->id != cockpitContactId || lock->hp >= cockpitContactHp) {
            throw std::runtime_error("cockpit shot missed the indicated contact");
        }
        key('C');
        ClearGameInput();
        if (game.combatCockpit) {
            throw std::runtime_error("cockpit shortcut did not restore chase view");
        }
        report << "PASS lateral thrust, unpowered drift, opposite thrust to stop, cockpit toggle and aimed "
                  "hit\n";

        origin = "natural idle run: no injected damage or defeat state";
        game.startRun(0xBADu);
        for (int i = 0; i < 60 * 180 && game.phase == Phase::Playing; ++i) {
            game.update({});
        }
        if (game.phase != Phase::Defeat || game.health > 0) {
            throw std::runtime_error("idle pilot did not naturally lose the run");
        }
        capture("34-natural-defeat");
        key('R');
        if (game.phase != Phase::Playing || !game.rogueMode || game.level != 1) {
            throw std::runtime_error("roguelike restart failed");
        }
        for (int i = 0; i < 180; ++i) {
            game.update({});
        }
        target(1280, 720);
        if (gameRenderer.uploadCount() != uploads || !gameRenderer.verifyGpu(report) ||
            glGetError() != GL_NO_ERROR) {
            throw std::runtime_error("GPU buffers changed or GL error after repeated frames");
        }
        report << "PASS MFC controls: ships, hangar, slots, start, pause, focus, menu and restart\n";
        game.returnToMenu();
        ClearGameInput();
        cleanup();
        return true;
    } catch (const std::exception& e) {
        report << "FAIL " << e.what() << "\n";
    }
    cleanup();
    return false;
}
