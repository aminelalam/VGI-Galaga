#include "pch.h"
#include "EntornVGIDoc.h"
#include "EntornVGIView.h"
#include "DemoMenuLayout.h"
#include "GameCamera3D.h"

namespace {
std::uint32_t nextRunSeed() {
    static std::uint32_t serial = 0x68E31DA4u;
    serial += 0x9E3779B9u;
    return std::uint32_t(std::chrono::high_resolution_clock::now().time_since_epoch().count()) ^ serial;
}

UINT gameKeyCode(UINT key, UINT flags) {
    if (key != VK_SHIFT) {
        return key;
    }
    // WM_KEYDOWN y WM_KEYUP comparten VK_SHIFT para las dos teclas Mayús.
    const UINT side = ::MapVirtualKey(flags & 0xff, MAPVK_VSC_TO_VK_EX);
    return side == VK_RSHIFT ? VK_RSHIFT : VK_LSHIFT;
}
}

void CEntornVGIView::ClearGameInput() {
    if (pointerInside) {
        ::SetCursor(::LoadCursor(nullptr, IDC_ARROW));
    }
    pointerInside = pointerFiring = pendingClick = false;
    game.pointerAim = {};
    if (GetCapture() == this && draggingVolume < 0) {
        ReleaseCapture();
    }
    gameKeys.fill(false);
    gameAccumulator = 0;
    gameClock = std::chrono::steady_clock::now();
}
void CEntornVGIView::OnGameDemo() {
    demoMode = true;
    static_cast<CMainFrame*>(AfxGetMainWnd())->SetDemoLayout(true);
    ClearGameInput();
    SetFocus();
    Invalidate(FALSE);
}
void CEntornVGIView::OnGameEnvironment() {
    if (!GLEW_VERSION_4_6) {
        AfxMessageBox(
            L"El entorno docente utiliza shaders OpenGL 4.6. El juego sigue disponible en OpenGL 3.3.");
        return;
    }
    if (game.phase == galaga::Phase::Playing) {
        game.pause();
    }
    demoMode = false;
    static_cast<CMainFrame*>(AfxGetMainWnd())->SetDemoLayout(false);
    ClearGameInput();
    SetFocus();
    Invalidate(FALSE);
}
void CEntornVGIView::OnKillFocus(CWnd* next) {
    EndVolumeDrag();
    if (game.phase == galaga::Phase::Playing) {
        game.pause();
    }
    ClearGameInput();
    CView::OnKillFocus(next);
    Invalidate(FALSE);
}
BOOL CEntornVGIView::PreTranslateMessage(MSG* message) {
    // Windows también envía F10 como tecla de sistema para activar la barra de menú.
    const bool keyDown = message->message == WM_KEYDOWN || message->message == WM_SYSKEYDOWN;
    const bool keyUp = message->message == WM_KEYUP || message->message == WM_SYSKEYUP;
    if ((keyDown || keyUp) && message->wParam == VK_F10) {
        if (keyDown) {
            GameKeyDown(VK_F10, UINT(message->lParam >> 16));
        } else {
            gameKeys[VK_F10] = false;
        }
        return TRUE;
    }
    if (demoMode && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)) {
        const UINT key = static_cast<UINT>(message->wParam);
        if (key == 'A' || key == 'D' || key == 'W' || key == 'S' || key == 'Q' || key == 'E' || key == 'C' ||
            key == 'H' || key == 'T' || key == 'M' || key == 'O' || key == VK_TAB || key == VK_F2 ||
            key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN || key == VK_SPACE ||
            key == 'P' || key == 'R' || key == 'F' || key == '1' || key == '2' || key == '3' || key == '4' ||
            key == VK_RETURN || key == VK_ESCAPE || key == VK_SHIFT || key == VK_LSHIFT || key == VK_RSHIFT) {
            if (message->message == WM_KEYDOWN) {
                OnKeyDown(key, 1, UINT(message->lParam >> 16));
            } else {
                OnKeyUp(key, 1, UINT(message->lParam >> 16));
            }
            return TRUE;
        }
    }
    return CView::PreTranslateMessage(message);
}
void CEntornVGIView::GameKeyDown(UINT key, UINT flags) {
    key = gameKeyCode(key, flags);
    if (key >= gameKeys.size()) {
        return;
    }
    const bool fresh = (flags & 0x4000) == 0 && !gameKeys[key];
    if (fresh && key != VK_LSHIFT && key != VK_RSHIFT) {
        GameCommand(key);
    }
    gameKeys[key] = true;
}

void CEntornVGIView::GameKeyUp(UINT key, UINT flags) {
    key = gameKeyCode(key, flags);
    if (key < gameKeys.size()) {
        gameKeys[key] = false;
    }
}

void CEntornVGIView::GameCommand(UINT key) {
    using namespace galaga;
    const auto phase = game.phase;
    if (key == VK_F10) {
        if (demoMode) {
            OnGameEnvironment();
        } else {
            OnGameDemo();
        }
    } else if (key == 'M') {
        auto audio = game.profile.audio;
        audio.muted = !audio.muted;
        game.profile.setAudio(audio);
        gameAudio.setSettings(game.profile.audio);
    } else if (key == VK_F2) {
        gameRenderer.toggleWireframe();
    } else if (phase == Phase::Menu) {
        if (key == VK_UP || key == 'W') {
            game.menuFocus = (game.menuFocus + ui::HomeCount - 1) % ui::HomeCount;
        } else if (key == VK_DOWN || key == 'S' || key == VK_TAB) {
            game.menuFocus = (game.menuFocus + 1) % ui::HomeCount;
        } else if (key == 'H') {
            game.openHangar();
        } else if (key == 'T') {
            game.openSlots();
        } else if (key == 'O') {
            game.openSettings();
        } else if (key == VK_RETURN || key == VK_SPACE) {
            switch (game.menuFocus) {
                case ui::Play:
                    game.phase = Phase::ShipSelect;
                    break;
                case ui::Hangar:
                    game.openHangar();
                    break;
                case ui::Audio:
                    game.openSettings();
                    break;
                case ui::Exit:
                    AfxGetMainWnd()->PostMessage(WM_CLOSE);
                    break;
            }
        }
    } else if (phase == Phase::Settings) {
        if (key == VK_ESCAPE || (key == VK_RETURN && game.settingsFocus == ui::Back)) {
            game.closePanel();
        } else if (key == VK_UP || key == 'W') {
            game.settingsFocus = (game.settingsFocus + ui::AudioCount - 1) % ui::AudioCount;
        } else if (key == VK_DOWN || key == 'S' || key == VK_TAB) {
            game.settingsFocus = (game.settingsFocus + 1) % ui::AudioCount;
        } else if (key == VK_LEFT || key == VK_RIGHT || key == 'A' || key == 'D' || key == VK_RETURN ||
                   key == VK_SPACE) {
            if (game.settingsFocus == ui::Mute) {
                GameCommand('M');
            } else if (game.settingsFocus < ui::Mute && key != VK_RETURN && key != VK_SPACE) {
                int value = game.profile.audio.effects;
                if (game.settingsFocus == ui::Music) {
                    value = game.profile.audio.music;
                }
                if (key == VK_LEFT || key == 'A') {
                    value -= 10;
                } else {
                    value += 10;
                }
                SetGameVolume(game.settingsFocus, value);
            }
        }
    } else if (phase == Phase::ShipSelect || phase == Phase::Hangar) {
        if (key >= '1' && key <= '3') {
            game.selectShip(int(key - '1'));
        } else if (key == VK_LEFT || key == 'A') {
            game.selectShip((game.selectedShip + 2) % 3);
        } else if (key == VK_RIGHT || key == 'D') {
            game.selectShip((game.selectedShip + 1) % 3);
        } else if (key == VK_RETURN) {
            game.startRun(nextRunSeed());
            ClearGameInput();
        } else if (key == VK_TAB) {
            if (game.profile.difficulty == Difficulty::Normal) {
                game.selectDifficulty(Difficulty::Hard);
            } else {
                game.selectDifficulty(Difficulty::Normal);
            }
        } else if (key == 'H' && phase == Phase::ShipSelect) {
            game.openHangar();
        } else if (key == 'T') {
            game.openSlots();
        } else if (phase == Phase::Hangar && (key == 'Q' || key == 'E')) {
            game.cycleSkin(key == 'Q' ? -1 : 1);
        } else if (key == VK_ESCAPE) {
            game.closePanel();
        }
    } else if (phase == Phase::Slots) {
        if (key == VK_RETURN || key == VK_SPACE) {
            game.spinSlots();
        } else if (key == VK_ESCAPE) {
            game.closePanel();
        } else if (key == 'H' && !game.slotSpinning) {
            game.closePanel();
            if (game.phase != Phase::Hangar) {
                game.openHangar();
            }
        }
    } else if (phase == Phase::Upgrade) {
        if (key >= '1' && key <= '3') {
            game.chooseUpgrade(int(key - '1'));
        } else if (key == VK_RETURN && game.offers.front() != galaga::ModuleType::None) {
            game.chooseUpgrade(0);
        } else if (key == VK_SPACE || key == VK_RETURN) {
            game.skipUpgrade();
        }
        if (game.phase == Phase::Playing) {
            ClearGameInput();
        }
    } else if (phase == Phase::Playing) {
        if (key >= '1' && key <= '4') {
            game.selectWeapon(int(key - '1'));
        } else if (key == 'C' && game.stage != Stage::Evasion) {
            game.combatCockpit = !game.combatCockpit;
            RefreshPointerAim();
        } else if (key == 'P' || key == VK_ESCAPE) {
            game.pause();
            ClearGameInput();
        }
    } else if (phase == Phase::Paused) {
        if (key == 'P') {
            game.pause();
            ClearGameInput();
        } else if (key == 'O') {
            game.openSettings();
        } else if (key == VK_ESCAPE) {
            game.returnToMenu();
            ClearGameInput();
        }
    } else if (phase == Phase::Victory || phase == Phase::Defeat) {
        if (key == 'R' || key == VK_RETURN) {
            game.startRun(nextRunSeed());
            ClearGameInput();
        } else if (key == VK_ESCAPE) {
            game.returnToMenu();
            ClearGameInput();
        }
    }
    if (phase == Phase::Settings && (game.phase != Phase::Settings || !demoMode)) {
        EndVolumeDrag();
    }
    SaveRogueProfile();
    Invalidate(FALSE);
}

void CEntornVGIView::SetGameVolume(int row, int level) {
    auto next = game.profile.audio;
    if (row == galaga::ui::Music) {
        next.music = level;
    } else {
        next.effects = level;
    }
    const int previousEffects = game.profile.audio.effects;
    game.profile.setAudio(next);
    gameAudio.setSettings(game.profile.audio);
    if (previousEffects != game.profile.audio.effects) {
        gameAudio.play(galaga::SoundEvent::Shot);
    }
    SaveRogueProfile();
    Invalidate(FALSE);
}

void CEntornVGIView::EndVolumeDrag() {
    if (draggingVolume < 0) {
        return;
    }
    draggingVolume = -1;
    if (GetCapture() == this) {
        ReleaseCapture();
    }
}

galaga::AimRay CEntornVGIView::AimAtClientPoint(CPoint point) {
    if (!demoMode || game.phase != galaga::Phase::Playing || game.stage == galaga::Stage::Evasion) {
        return {};
    }
    CRect client;
    GetClientRect(&client);
    const auto v = galaga::ui::fitViewport(client.Width(), client.Height());
    const int top = client.Height() - v.bottom - v.height;
    if (v.width <= 0 || v.height <= 0 || point.x < v.left || point.x >= v.left + v.width || point.y < top ||
        point.y >= top + v.height) {
        return {};
    }
    return galaga::camera3d::pointerRay(
        game, {(point.x - v.left) * 1280.0f / v.width, (point.y - top) * 720.0f / v.height});
}

void CEntornVGIView::RefreshPointerAim() {
    game.pointerAim = pointerInside ? AimAtClientPoint(aimPointer) : galaga::AimRay{};
}

void CEntornVGIView::OnMouseLeave() {
    pointerInside = false;
    game.pointerAim = {};
    CView::OnMouseLeave();
}

void CEntornVGIView::OnCaptureChanged(CWnd* next) {
    if (next && next->GetSafeHwnd() == m_hWnd) {
        CView::OnCaptureChanged(next);
        return;
    }
    if (pointerFiring) {
        pointerInside = pendingClick = false;
        game.pointerAim = {};
    }
    pointerFiring = false;
    draggingVolume = -1;
    CView::OnCaptureChanged(next);
}

bool CEntornVGIView::GamePointer(CPoint point, bool activate) {
    using namespace galaga;
    if (game.phase == Phase::Playing) {
        aimPointer = point;
        pointerInside = true;
        TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0};
        ::TrackMouseEvent(&tracking);
        RefreshPointerAim();
        if (activate && game.pointerAim.active) {
            clickPointer = point;
            pointerFiring = pendingClick = true;
            if (::GetCapture() != m_hWnd) {
                SetCapture();
            }
        }
        return game.pointerAim.active;
    }
    CRect client;
    GetClientRect(&client);
    const auto view = ui::fitViewport(client.Width(), client.Height());
    if (view.width <= 0 || view.height <= 0) {
        return false;
    }
    const int top = client.Height() - view.height - view.bottom;
    const float x = (point.x - view.left) * 1280.0f / view.width;
    const float y = (point.y - top) * 720.0f / view.height;
    auto volumeAtPointer = [&](int row) {
        const auto bar = ui::volumeTrack(row);
        const float fraction = std::clamp((x - bar.x) / bar.w, 0.0f, 1.0f);
        SetGameVolume(row, int(std::round(fraction * 10)) * 10);
    };
    if (draggingVolume >= 0) {
        if (!activate && game.phase == Phase::Settings && GetCapture() == this) {
            volumeAtPointer(draggingVolume);
            return true;
        }
        EndVolumeDrag();
    }

    // Cada botón comparte la orden del teclado. Un clic no deja una tecla
    // pulsada al empezar el vuelo ni al cerrar la pantalla de recompensas.
    auto button = [&](ui::Rect box, UINT shortcut) {
        if (!box.contains(x, y)) {
            return false;
        }
        if (activate) {
            GameCommand(shortcut);
        }
        return true;
    };
    switch (game.phase) {
        case Phase::Menu:
            for (int i = 0; i < ui::HomeCount; ++i) {
                if (!ui::homeButton(i).contains(x, y)) {
                    continue;
                }
                game.menuFocus = i;
                if (activate) {
                    GameCommand(VK_RETURN);
                }
                return true;
            }
            return false;
        case Phase::Settings:
            for (int row : {ui::Music, ui::Effects}) {
                if (!ui::audioRow(row).contains(x, y)) {
                    continue;
                }
                game.settingsFocus = row;
                if (button(ui::lessVolume(row), VK_LEFT) || button(ui::moreVolume(row), VK_RIGHT)) {
                    return true;
                }
                const auto bar = ui::volumeTrack(row);
                if (!bar.contains(x, y)) {
                    return false;
                }
                if (activate) {
                    draggingVolume = row;
                    SetCapture();
                    volumeAtPointer(row);
                }
                return true;
            }
            if (ui::audioRow(ui::Mute).contains(x, y)) {
                game.settingsFocus = ui::Mute;
                return button(ui::audioRow(ui::Mute), 'M');
            }
            if (ui::audioBack.contains(x, y)) {
                game.settingsFocus = ui::Back;
            }
            return button(ui::audioBack, VK_ESCAPE);
        case Phase::ShipSelect:
            for (int index = 0; index < 2; ++index) {
                if (!ui::difficultyButton(index).contains(x, y)) {
                    continue;
                }
                if (activate) {
                    game.selectDifficulty(index == 0 ? Difficulty::Normal : Difficulty::Hard);
                    SaveRogueProfile();
                    Invalidate(FALSE);
                }
                return true;
            }
            for (int ship = 0; ship < 3; ++ship) {
                if (button(ui::shipCard(ship), '1' + ship)) {
                    return true;
                }
            }
            return button(ui::launch, VK_RETURN) || button(ui::hangar, 'H') || button(ui::slots, 'T') ||
                   button(ui::selectorBack, VK_ESCAPE);
        case Phase::Hangar:
            for (int skin = 0; skin < Game3D::SkinCount; ++skin) {
                if (game.skinUnlocked(skin) && ui::paint(skin).contains(x, y)) {
                    if (activate) {
                        game.equipSkin(skin);
                        SaveRogueProfile();
                        Invalidate(FALSE);
                    }
                    return true;
                }
            }
            return button(ui::previousShip, VK_LEFT) || button(ui::nextShip, VK_RIGHT) ||
                   button(ui::hangarLaunch, VK_RETURN) || button(ui::hangarBack, VK_ESCAPE) ||
                   button(ui::hangarSlots, 'T');
        case Phase::Slots:
            return !game.slotSpinning && (button(ui::spin, VK_RETURN) || button(ui::slotsHangar, 'H') ||
                                          button(ui::slotsBack, VK_ESCAPE));
        case Phase::Paused:
            return button(ui::resume, 'P') || button(ui::pauseSettings, 'O') ||
                   button(ui::abandon, VK_ESCAPE);
        case Phase::Upgrade: {
            const int count = int(game.offers.size() -
                                  std::count(game.offers.begin(), game.offers.end(), ModuleType::None));
            for (int i = 0; i < count; ++i) {
                if (button(ui::upgradeCard(i, count), '1' + i)) {
                    return true;
                }
            }
            return button(ui::continueUpgrade, VK_SPACE);
        }
        default:
            return false;
    }
}
galaga::Input CEntornVGIView::ReadGameInput() {
    RefreshPointerAim();
    const bool orbitControls = game.usesOrbit();
    // Un clic breve conserva el píxel donde se pulsó aunque el puntero se
    // mueva o salga de la ventana antes del siguiente paso fijo.
    if (pendingClick) {
        game.pointerAim = AimAtClientPoint(clickPointer);
    }
    const bool fire = gameKeys[VK_SPACE] || (game.pointerAim.active && (pointerFiring || pendingClick));
    pendingClick = false;
    const bool orbitWithWasd = orbitControls && (gameKeys[VK_LSHIFT] || gameKeys[VK_RSHIFT]);
    galaga::Input input;
    input.left = (!orbitWithWasd && gameKeys['A']) || (!orbitControls && gameKeys[VK_LEFT]);
    input.right = (!orbitWithWasd && gameKeys['D']) || (!orbitControls && gameKeys[VK_RIGHT]);
    input.up = (!orbitWithWasd && gameKeys['W']) || (!orbitControls && gameKeys[VK_UP]);
    input.down = (!orbitWithWasd && gameKeys['S']) || (!orbitControls && gameKeys[VK_DOWN]);
    input.fire = fire;
    input.special = gameKeys['Q'];
    input.approach = gameKeys['R'];
    input.retreat = gameKeys['F'];
    if (orbitControls) {
        const bool left = gameKeys[VK_LEFT] || (orbitWithWasd && gameKeys['A']);
        const bool right = gameKeys[VK_RIGHT] || (orbitWithWasd && gameKeys['D']);
        const bool up = gameKeys[VK_UP] || (orbitWithWasd && gameKeys['W']);
        const bool down = gameKeys[VK_DOWN] || (orbitWithWasd && gameKeys['S']);
        input.orbitSteer = {float(right) - float(left), float(up) - float(down)};
    }
    return input;
}

void CEntornVGIView::GameTick() {
    using galaga::Phase;
    const auto now = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(now - gameClock).count();
    gameClock = now;
    const bool base = galaga::isBaseScreen(game.phase) || game.phase == Phase::Upgrade;
    auto music = galaga::MusicScene::Silent;
    if (demoMode && base) {
        music = galaga::MusicScene::Menu;
    } else if (demoMode && game.phase == Phase::Playing) {
        music = galaga::MusicScene::Combat;
    }
    gameAudio.setScene(music);
    gameAudio.tick();
    if (!demoMode) {
        gameAccumulator = 0;
        return;
    }

    // Ni el vuelo ni los rodillos avanzan si otra ventana tiene el control.
    if (GetForegroundWindow() != AfxGetMainWnd() || GetFocus() != this) {
        if (game.phase == Phase::Playing) {
            game.pause();
        }
        ClearGameInput();
        Invalidate(FALSE);
        return;
    }
    const float uiStep = float(std::clamp(elapsed, 0.0, .1));
    const bool spinning = game.slotSpinning;
    if (game.phase != Phase::Paused) {
        game.advanceUi(uiStep);
    }
    if (spinning && !game.slotSpinning) {
        gameAudio.play(galaga::SoundEvent::Transition);
    }
    if (game.phase != Phase::Playing) {
        gameAccumulator = 0;
        SaveRogueProfile();
        Invalidate(FALSE);
        return;
    }

    gameAccumulator += std::min(elapsed, .1);
    const int oldShots = game.shots, oldHits = game.hits, oldLives = game.lives, oldLevel = game.level;
    const float oldHealth = game.health;
    const auto oldStage = game.stage;
    int steps = 0;
    while (gameAccumulator >= galaga::Game3D::Step && steps++ < 5) {
        game.update(ReadGameInput());
        gameAccumulator -= galaga::Game3D::Step;
        if (game.phase != Phase::Playing) {
            ClearGameInput();
            break;
        }
    }
    if (gameAccumulator >= galaga::Game3D::Step) {
        gameAccumulator = std::fmod(gameAccumulator, double(galaga::Game3D::Step));
    }
    if (game.shots > oldShots) {
        gameAudio.play(galaga::SoundEvent::Shot);
    }
    if (game.hits > oldHits) {
        gameAudio.play(galaga::SoundEvent::Hit);
    }
    if (game.lives < oldLives || game.health < oldHealth) {
        gameAudio.play(galaga::SoundEvent::Damage);
    }
    if (game.stage != oldStage || game.level != oldLevel || game.phase == Phase::Upgrade) {
        gameAudio.play(galaga::SoundEvent::Transition);
    }
    if (game.phase == Phase::Victory) {
        gameAudio.play(galaga::SoundEvent::Victory);
    }
    if (game.phase == Phase::Defeat) {
        gameAudio.play(galaga::SoundEvent::Defeat);
    }
    SaveRogueProfile();
    Invalidate(FALSE);
}
