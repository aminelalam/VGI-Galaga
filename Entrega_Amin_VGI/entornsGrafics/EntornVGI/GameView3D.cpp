#include "pch.h"
#include "EntornVGIDoc.h"
#include "EntornVGIView.h"

namespace {
std::uint32_t nextRunSeed() {
    static std::uint32_t serial = 0x68E31DA4u;
    serial += 0x9E3779B9u;
    return std::uint32_t(std::chrono::high_resolution_clock::now().time_since_epoch().count()) ^ serial;
}
}

void CEntornVGIView::ClearGameInput() {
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
        AfxMessageBox(L"El entorno docente utiliza shaders OpenGL 4.6. El juego sigue disponible en OpenGL 3.3.");
        return;
    }
    if (game.phase == galaga::Phase::Playing) game.pause();
    demoMode = false;
    static_cast<CMainFrame*>(AfxGetMainWnd())->SetDemoLayout(false);
    ClearGameInput();
    SetFocus();
    Invalidate(FALSE);
}
void CEntornVGIView::OnKillFocus(CWnd* next) {
    if (game.phase == galaga::Phase::Playing) game.pause();
    ClearGameInput();
    CView::OnKillFocus(next);
    Invalidate(FALSE);
}
BOOL CEntornVGIView::PreTranslateMessage(MSG* message) {
    if ((message->message == WM_KEYDOWN || message->message == WM_KEYUP) && message->wParam == VK_F10) {
        if (message->message == WM_KEYDOWN) GameKeyDown(VK_F10, UINT(message->lParam >> 16));
        else gameKeys[VK_F10] = false;
        return TRUE;
    }
    if (demoMode && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)) {
        const UINT key = static_cast<UINT>(message->wParam);
        if (key == 'A' || key == 'D' || key == 'W' || key == 'S' || key == 'Q' || key == 'E' ||
            key == 'H' || key == 'T' || key == 'Z' || key == 'X' || key == 'C' || key == 'M' || key == VK_F2 ||
            key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN || key == VK_SPACE ||
            key == 'P' || key == 'R' || key == '1' || key == '2' || key == '3' || key == '4' ||
            key == VK_RETURN || key == VK_ESCAPE) {
            if (message->message == WM_KEYDOWN) OnKeyDown(key, 1, UINT(message->lParam >> 16));
            else OnKeyUp(key, 1, UINT(message->lParam >> 16));
            return TRUE;
        }
    }
    return CView::PreTranslateMessage(message);
}
void CEntornVGIView::GameKeyDown(UINT key, UINT flags) {
    if (key >= gameKeys.size()) return;
    const bool fresh = (flags & 0x4000) == 0 && !gameKeys[key];
    if (fresh) {
        using galaga::Phase;
        const auto phase = game.phase;
        if (key == VK_F10) { if (demoMode) OnGameEnvironment(); else OnGameDemo(); }
        else if (key == 'M') gameAudio.setMuted(!gameAudio.isMuted());
        else if (key == VK_F2) gameRenderer.toggleWireframe();
        else if (phase == Phase::Menu || phase == Phase::Hangar) {
            if (key >= '1' && key <= '3') game.selectShip(int(key - '1'));
            else if (key == VK_RETURN) { game.startRun(nextRunSeed()); ClearGameInput(); }
            else if (key == 'H' && phase == Phase::Menu) game.openHangar();
            else if (key == 'T') game.openSlots();
            else if (phase == Phase::Hangar && (key == 'Q' || key == 'E')) game.cycleSkin(key == 'Q' ? -1 : 1);
            else if (phase == Phase::Hangar && key == VK_ESCAPE) game.closePanel();
        } else if (phase == Phase::Slots) {
            if (key == VK_RETURN || key == VK_SPACE) game.spinSlots();
            else if (key == VK_ESCAPE) game.closePanel();
            else if (key == 'H' && !game.slotSpinning) {
                game.closePanel();
                if (game.phase == Phase::Menu) game.openHangar();
            }
        } else if (phase == Phase::Upgrade) {
            if (key == 'Z' || key == 'X' || key == 'C') game.selectEquipSlot(key == 'Z' ? 0 : key == 'X' ? 1 : 2);
            else if (key >= '1' && key <= '3') { game.chooseUpgrade(int(key - '1')); ClearGameInput(); }
            else if (key == VK_RETURN) { game.chooseUpgrade(0); ClearGameInput(); }
            else if (key == VK_SPACE) { game.skipUpgrade(); ClearGameInput(); }
        } else if (phase == Phase::Playing) {
            if (key >= '1' && key <= '4') game.selectWeapon(int(key - '1'));
            else if (key == 'P' || key == VK_ESCAPE) { game.pause(); ClearGameInput(); }
        } else if (phase == Phase::Paused) {
            if (key == 'P') { game.pause(); ClearGameInput(); }
            else if (key == VK_ESCAPE) { game.returnToMenu(); ClearGameInput(); }
        } else if (phase == Phase::Victory || phase == Phase::Defeat) {
            if (key == 'R' || key == VK_RETURN) { game.startRun(nextRunSeed()); ClearGameInput(); }
            else if (key == VK_ESCAPE) { game.returnToMenu(); ClearGameInput(); }
        }
        SaveRogueProfile();
    }
    gameKeys[key] = true;
    Invalidate(FALSE);
}
void CEntornVGIView::GameTick() {
    using galaga::Phase;
    const auto now = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(now - gameClock).count();
    gameClock = now;
    const bool base = game.phase == Phase::Menu || game.phase == Phase::Hangar ||
        game.phase == Phase::Slots || game.phase == Phase::Upgrade;
    gameAudio.setScene(!demoMode ? galaga::MusicScene::Silent : base ? galaga::MusicScene::Menu :
        game.phase == Phase::Playing ? galaga::MusicScene::Combat : galaga::MusicScene::Silent);
    gameAudio.tick();
    if (!demoMode) { gameAccumulator = 0; return; }

    // Ni el vuelo ni los rodillos avanzan si otra ventana tiene el control.
    if (GetForegroundWindow() != AfxGetMainWnd() || GetFocus() != this) {
        if (game.phase == Phase::Playing) game.pause();
        ClearGameInput();
        Invalidate(FALSE);
        return;
    }
    const float uiStep = float(std::clamp(elapsed, 0.0, .1));
    const bool spinning = game.slotSpinning;
    if (game.phase != Phase::Paused) game.advanceUi(uiStep);
    if (spinning && !game.slotSpinning) gameAudio.play(galaga::SoundEvent::Transition);
    if (game.phase != Phase::Playing) {
        gameAccumulator = 0;
        SaveRogueProfile();
        Invalidate(FALSE);
        return;
    }

    gameAccumulator += std::min(elapsed, .1);
    const galaga::Input input{gameKeys['A'] || gameKeys[VK_LEFT],gameKeys['D'] || gameKeys[VK_RIGHT],gameKeys[VK_SPACE],
        gameKeys['W'] || gameKeys[VK_UP],gameKeys['S'] || gameKeys[VK_DOWN],gameKeys['Q']};
    const int oldShots = game.shots, oldHits = game.hits, oldLives = game.lives, oldLevel = game.level;
    const float oldHealth = game.health;
    const auto oldStage = game.stage;
    int steps = 0;
    while (gameAccumulator >= galaga::Game3D::Step && steps++ < 5) {
        game.update(input);
        gameAccumulator -= galaga::Game3D::Step;
        if (game.phase != Phase::Playing) { gameAccumulator = 0; break; }
    }
    if (gameAccumulator >= galaga::Game3D::Step) gameAccumulator = std::fmod(gameAccumulator, double(galaga::Game3D::Step));
    if (game.shots > oldShots) gameAudio.play(galaga::SoundEvent::Shot);
    if (game.hits > oldHits) gameAudio.play(galaga::SoundEvent::Hit);
    if (game.lives < oldLives || game.health < oldHealth) gameAudio.play(galaga::SoundEvent::Damage);
    if (game.stage != oldStage || game.level != oldLevel || game.phase == Phase::Upgrade) gameAudio.play(galaga::SoundEvent::Transition);
    if (game.phase == Phase::Victory) gameAudio.play(galaga::SoundEvent::Victory);
    if (game.phase == Phase::Defeat) gameAudio.play(galaga::SoundEvent::Defeat);
    SaveRogueProfile();
    Invalidate(FALSE);
}
