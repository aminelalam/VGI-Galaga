#include "pch.h"
#include "EntornVGIDoc.h"
#include "EntornVGIView.h"
#include "DemoMenuLayout.h"
#include "RogueProfileStorage.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace {
// Read the opening from the visible wall; do not predict the spawn sequence.
galaga::Vec2 openingAt(const galaga::Game3D& game, float wallY) {
    std::vector<float> xs, zs;
    for (const auto& obstacle : game.obstacles) {
        if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > .1f) continue;
        if (std::none_of(xs.begin(), xs.end(), [&](float x) { return std::abs(x - obstacle.pos.x) < .01f; }))
            xs.push_back(obstacle.pos.x);
        if (std::none_of(zs.begin(), zs.end(), [&](float z) { return std::abs(z - obstacle.z) < .01f; }))
            zs.push_back(obstacle.z);
    }
    galaga::Vec2 target{game.player.x, game.playerZ};
    float bestDistance = 1e9f;
    for (float z : zs) for (float x : xs) {
        bool free = true;
        for (const auto& obstacle : game.obstacles) {
            if (!obstacle.alive || std::abs(obstacle.pos.y - wallY) > .1f) continue;
            const float dx = x - obstacle.pos.x, dz = z - obstacle.z;
            const float radius = obstacle.radius + galaga::Game3D::PlayerRadius + .15f;
            if (dx * dx + dz * dz < radius * radius) free = false;
        }
        const float dx = x - game.player.x, dz = z - game.playerZ;
        const float distance = dx * dx + dz * dz;
        if (free && distance < bestDistance) {
            bestDistance = distance;
            target = {x, z};
        }
    }
    return target;
}

// Same ordinary-input pilot used by Game3DTests: no state or collider changes.
galaga::Input campaignInput(const galaga::Game3D& game) {
    float targetX = game.player.x, targetZ = game.playerZ;
    if (game.stage == galaga::Stage::Evasion) {
        float nearestY = 1e9f;
        for (const auto& obstacle : game.obstacles)
            if (obstacle.alive && obstacle.pos.y > game.player.y - obstacle.radius - galaga::Game3D::PlayerRadius)
                nearestY = std::min(nearestY, obstacle.pos.y);
        const auto opening = openingAt(game, nearestY);
        targetX = opening.x;
        targetZ = opening.y;
    } else {
        float closest = 1e9f;
        for (const auto& enemy : game.enemies) {
            if (!enemy.alive || enemy.timer < 0 || enemy.phase == galaga::EnemyPhase::Entering ||
                enemy.phase == galaga::EnemyPhase::Returning) continue;
            const float flight = std::max(0.f, (enemy.pos.y - game.player.y) / galaga::Game3D::PlayerShotSpeed);
            const float x = enemy.pos.x + enemy.velocityX * flight;
            const float z = enemy.z + enemy.velocityZ * flight;
            const float dx = x - game.player.x, dz = z - game.playerZ;
            float distance = dx * dx + dz * dz;
            if (enemy.phase == galaga::EnemyPhase::Diving) distance += 30;
            if (distance < closest) {
                closest = distance;
                targetX = std::clamp(x, -galaga::Game3D::PlayerLimitX, galaga::Game3D::PlayerLimitX);
                targetZ = std::clamp(z, galaga::Game3D::PlayerMinZ, galaga::Game3D::PlayerMaxZ);
            }
        }
        for (const auto& bullet : game.bullets) {
            if (bullet.ally || !bullet.alive || bullet.forwardSpeed() >= 0) continue;
            const float flight = (game.player.y - bullet.pos.y) / bullet.forwardSpeed();
            if (flight < 0 || flight > .75f) continue;
            const float x = bullet.pos.x + bullet.velocityX * flight;
            const float z = bullet.z + bullet.velocityZ * flight;
            const float dx = game.player.x - x, dz = game.playerZ - z;
            if (dx * dx + dz * dz < 1.1f) {
                targetZ = game.playerZ < .7f ? game.playerZ + 1.8f : game.playerZ - 1.8f;
                targetX = game.player.x < 0 ? game.player.x + 1.5f : game.player.x - 1.5f;
            }
        }
    }
    return {game.player.x > targetX + .07f, game.player.x < targetX - .07f,
        game.stage != galaga::Stage::Evasion, game.playerZ < targetZ - .07f,
        game.playerZ > targetZ + .07f, game.stage == galaga::Stage::Boss};
}
}


bool CEntornVGIView::VerifyDemoRendering() {
    using namespace galaga;
    const auto folder=Renderer2D::executableDirectory()/L"verification";
    std::filesystem::create_directories(folder);
    std::ofstream report(folder/L"render-report.txt");
    GLuint fbo=0,color=0,depth=0;
    auto cleanup=[&] {
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        if(fbo)glDeleteFramebuffers(1,&fbo);
        if(color)glDeleteTextures(1,&color);
        if(depth)glDeleteRenderbuffers(1,&depth);
        wglMakeCurrent(nullptr,nullptr);
    };
    try {
        if(!gameRendererReady)throw std::runtime_error("renderer not initialized");
        wglMakeCurrent(m_pDC->GetSafeHdc(),m_hRC);
        report<<"OpenGL: "<<glGetString(GL_VERSION)<<"\nRenderer: "<<glGetString(GL_RENDERER)<<"\n";
        report<<"Scope: Control 2 demo, OpenGL frames and MFC input; prepared gameplay states are labelled.\n";
        if(!gameRenderer.verifyGpu(report))throw std::runtime_error("invalid static GPU model buffers");
        const auto uploads=gameRenderer.uploadCount();
        glGenFramebuffers(1,&fbo);glGenTextures(1,&color);glGenRenderbuffers(1,&depth);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        auto target=[&](int width,int height) {
            glBindTexture(GL_TEXTURE_2D,color);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
            glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("incomplete framebuffer");
        };
        target(64,64);
        if(!gameRenderer.verifyLighting(report))throw std::runtime_error("original-skin lighting regression");
        auto hash=[](const std::vector<unsigned char>& bytes) {
            unsigned long long value=1469598103934665603ull;
            for(auto byte:bytes)value=(value^byte)*1099511628211ull;
            return value;
        };
        const char* origin="fixture: prepared presentation state";
        auto capture=[&](const std::string& name,int width=1280,int height=720,bool gallery=false,float angle=.25f) {
            target(width,height);
            if(gallery)gameRenderer.modelGallery(width,height,angle);else gameRenderer.draw(game,width,height);
            glFinish();
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error in "+name);
            std::vector<unsigned char> data(size_t(width)*height*4),flipped(data.size());
            glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
            for(int y=0;y<height;++y)memcpy(flipped.data()+size_t(y)*width*4,data.data()+size_t(height-1-y)*width*4,size_t(width)*4);
            for(size_t pixel=3;pixel<flipped.size();pixel+=4)flipped[pixel]=255;
            if(!SOIL_save_image((folder/(name+".png")).string().c_str(),SOIL_SAVE_TYPE_PNG,width,height,4,flipped.data()))
                throw std::runtime_error("PNG capture failed: "+name);
            std::vector<float> z(size_t(width)*height);glReadPixels(0,0,width,height,GL_DEPTH_COMPONENT,GL_FLOAT,z.data());
            const auto written=std::count_if(z.begin(),z.end(),[](float v){return v<.99999f;});
            if(gallery||game.phase==Phase::Menu||game.phase==Phase::ShipSelect||game.phase==Phase::Hangar||game.phase==Phase::Playing)
                if(written<30)throw std::runtime_error("solid geometry did not write depth: "+name);
            report<<"PASS "<<name<<" "<<width<<"x"<<height<<"; "<<written<<" depth pixels; origin="<<origin<<"\n";
            return hash(data);
        };
        auto key=[&](UINT code){GameKeyDown(code,0);OnKeyUp(code,1,0);};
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
            if (demoMode) throw std::runtime_error("F10 did not open the teaching view");
            pressF10();
            if (!demoMode) throw std::runtime_error("F10 did not restore the game");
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
        AfxGetMainWnd()->SendMessage(WM_COMMAND,ID_FILE_NEW);
        int documentCount=0;
        POSITION templates=AfxGetApp()->GetFirstDocTemplatePosition();
        while(templates) {
            auto* docTemplate=AfxGetApp()->GetNextDocTemplate(templates);
            POSITION documents=docTemplate->GetFirstDocPosition();
            while(documents){docTemplate->GetNextDoc(documents);++documentCount;}
        }
        if(documentCount!=1)throw std::runtime_error("New created a second independent game profile");
        report<<"PASS MFC New reuses the single game document\n";
        game = Game3D{};
        ClearGameInput();
        origin = "normal menu input on a fresh profile";
        capture("00-portada");
        if (gameRenderer.samplesPerPixel() < 2) throw std::runtime_error("no multisampling on the verification target");
        report << "PASS multisample rendering: " << gameRenderer.samplesPerPixel() << " samples per pixel\n";
        key(VK_DOWN); key(VK_DOWN); key(VK_RETURN);
        if (game.phase != Phase::Settings) throw std::runtime_error("settings keyboard navigation failed");
        key(VK_LEFT);
        clickButton(ui::lessVolume(ui::Effects));
        clickButton(ui::lessVolume(ui::Effects));
        const auto track = ui::volumeTrack(ui::Music);
        const auto dragStart = clientPoint(track.x + .8f * track.w, track.y + track.h / 2);
        const auto dragEnd = clientPoint(track.x + .6f * track.w, track.y + track.h / 2);
        OnLButtonDown(MK_LBUTTON, dragStart);
        OnMouseMove(MK_LBUTTON, dragEnd);
        OnLButtonUp(0, dragEnd);
        if (game.profile.audio.music != 60 || game.profile.audio.effects != 80)
            throw std::runtime_error("music slider drag or independent effect volume failed");
        clickButton(ui::audioRow(ui::Mute));
        if (!game.profile.audio.muted) throw std::runtime_error("mute click failed");
        key('M');
        if (game.profile.audio.muted || game.profile.audio.music != 60 || game.profile.audio.effects != 80)
            throw std::runtime_error("global mute lost the channel levels");
        capture("00-ajustes-audio");
        clickButton(ui::audioBack);
        if (game.phase != Phase::Menu) throw std::runtime_error("settings did not return to home");
        clickButton(ui::homeButton(ui::Play));
        if (game.phase != Phase::ShipSelect) throw std::runtime_error("Play did not open ship selection");
        capture("01-final-menu");
        key(VK_LEFT);
        if (game.selectedShip != 2) throw std::runtime_error("left did not wrap to Doble Motor");
        key('D');
        if (game.selectedShip != 0) throw std::runtime_error("D did not wrap to Flecha");
        clickHud(640, 360);
        if (game.phase != Phase::ShipSelect || game.selectedShip != 1)
            throw std::runtime_error("clicking Delta should only select the ship");
        key(VK_TAB); key(VK_TAB);
        if (game.profile.difficulty != Difficulty::Normal) throw std::runtime_error("difficulty keyboard toggle failed");
        clickButton(ui::difficultyButton(1));
        clickHud(640, 573);
        if (game.phase != Phase::Playing || game.selectedShip != 1 || game.profile.difficulty != Difficulty::Hard ||
            game.level != 1 || game.enemies.size() != 15)
            throw std::runtime_error("launch did not start a hard sector with Delta");
        for (int tick=0; tick<210; ++tick) game.update({});
        capture("35-modo-dificil");
        key('P');
        const auto pausedTime = game.time;
        clickButton(ui::pauseSettings);
        if (game.phase != Phase::Settings) throw std::runtime_error("pause settings button failed");
        game.update({});
        key(VK_ESCAPE);
        if (game.phase != Phase::Paused || game.time != pausedTime) throw std::runtime_error("settings advanced the paused run");
        key(VK_ESCAPE);
        clickButton(ui::homeButton(ui::Hangar));
        if (game.phase != Phase::Hangar) throw std::runtime_error("hangar button did not open the hangar");
        clickHud(570, 203);
        if (game.selectedShip != 2) throw std::runtime_error("hangar arrow did not switch ship");
        clickHud(930, 262);
        if (game.currentSkin() != 0) throw std::runtime_error("clicked a locked paint");
        game.profile.unlockedSkins |= 1u << 1;
        clickHud(930, 262);
        if (game.currentSkin() != 1 || game.profile.selectedSkins[1] != 0)
            throw std::runtime_error("paint click did not equip only the selected ship");
        clickHud(370, 663);
        if (game.phase != Phase::Menu) throw std::runtime_error("hangar back button failed");
        report<<"PASS title, sound settings, volume drag, mute, hard launch, pause return, hangar and ship selection\n";
        game=Game3D{};ClearGameInput();
        key(VK_RETURN);
        key('2');if(game.selectedShip!=1)throw std::runtime_error("ship selection failed");
        capture("02-menu-delta");key('3');capture("03-menu-doble-motor");
        key('H');if(game.phase!=Phase::Hangar)throw std::runtime_error("hangar hotkey failed");
        capture("04-hangar-original");
        const auto baseHealth=game.maxHealth;
        game.profile.unlockedSkins=(1u<<Game3D::SkinCount)-1u;
        std::vector<unsigned long long> skinHashes;
        for(int skin=0;skin<Game3D::SkinCount;++skin) {
            game.profile.selectedSkins[game.selectedShip]=skin;
            capture("05-skin-"+std::to_string(skin));
            std::vector<unsigned char> modelPixels(440*280*4);
            glReadPixels(150,220,440,280,GL_RGBA,GL_UNSIGNED_BYTE,modelPixels.data());
            skinHashes.push_back(hash(modelPixels));
        }
        std::sort(skinHashes.begin(),skinHashes.end());
        if(std::unique(skinHashes.begin(),skinHashes.end())!=skinHashes.end())
            throw std::runtime_error("two skins render identically on the ship itself");
        if(game.maxHealth!=baseHealth)throw std::runtime_error("a cosmetic skin changed gameplay stats");
        report<<"PASS 9 distinct ship-region skin renders; cosmetic stats unchanged\n";
        capture("06-hangar-4x3",1024,768);

        game=Game3D{};ClearGameInput();
        origin="normal menu actions with the initial 120 game credits";
        key('T');if(game.phase!=Phase::Slots)throw std::runtime_error("slots hotkey failed");
        capture("07-slots-ready");
        const int initialCredits=game.profile.credits;
        key(VK_RETURN);
        if(!game.slotSpinning||game.profile.credits!=initialCredits-Game3D::SlotCost+game.slotRewardCredits)
            throw std::runtime_error("slot spin was not charged exactly once");
        const int charged=game.profile.credits;key(VK_RETURN);
        if(game.profile.credits!=charged)throw std::runtime_error("double slot charge");
        for(int i=0;i<55;++i)game.advanceUi(Game3D::Step);
        capture("08-slots-spinning");
        for(int i=0;i<120;++i)game.advanceUi(Game3D::Step);
        if(game.slotSpinning)throw std::runtime_error("slot animation did not finish");
        capture("09-slots-result");capture("10-slots-result-4x3",1024,768);
        key(VK_ESCAPE);if(game.phase!=Phase::Menu)throw std::runtime_error("slot panel did not close");
        origin="fixture: all skins unlocked for the visual catalogue";
        game.profile.unlockedSkins=(1u<<Game3D::SkinCount)-1u;
        key('H');key('E');capture("11-hangar-equipped");key(VK_ESCAPE);

        key(VK_RETURN);key(VK_RETURN);
        if(!game.rogueMode||game.phase!=Phase::Playing)throw std::runtime_error("Enter did not launch from ship selection");
        game.startRun(0xA17E5u);game.selectWeapon(2);
        origin="fixture: health display and regeneration on an otherwise normal run";
        game.health=35;game.regenDelay=5.f;game.damageFlash=.2f;
        for(auto& enemy:game.enemies)enemy.timer=-100.f;
        capture("12-health-damaged");
        for(int tick=0;tick<360;++tick)game.update({});
        if(game.health<=35||game.health>game.maxHealth)throw std::runtime_error("health did not regenerate after its delay");
        capture("13-health-regenerating");capture("14-health-4x3",1024,768);
        key('P');const float hp=game.health,elapsed=game.time;
        for(int tick=0;tick<120;++tick)game.update({false,true,true});
        if(game.phase!=Phase::Paused||game.health!=hp||game.time!=elapsed)throw std::runtime_error("pause changed health or gameplay");
        capture("15-pause-controls");key('P');OnKillFocus(nullptr);
        if(game.phase!=Phase::Paused)throw std::runtime_error("focus loss did not pause");
        key(VK_ESCAPE);

        game.startRun(0x51A7u);game.selectWeapon(2);
        origin="natural roguelike pilot: ordinary movement, fire, weapons and draft choices";
        int lastLevel=0,capturedUpgrades=0;
        bool sectorCaptured=false;
        for(int tick=0;tick<60*600 && game.level<=12 && game.phase!=Phase::Defeat;++tick) {
            game.advanceUi(Game3D::Step);
            if(game.level!=lastLevel) {lastLevel=game.level;sectorCaptured=false;}
            if(game.phase==Phase::Upgrade) {
                if(capturedUpgrades<3)capture("20-upgrade-"+std::to_string(capturedUpgrades+1));
                ++capturedUpgrades;
                int choice=-1,best=-100;
                for(int option=0;option<3;++option) {
                    const auto type=game.offers[option];
                    if (type == ModuleType::None) continue;
                    const int owned=game.modulePower(type);
                    const int rank=owned>0?100-owned: type==ModuleType::Damage?60:type==ModuleType::FireRate?50:type==ModuleType::Regen?40:20;
                    if(rank>best){best=rank;choice=option;}
                }
                const int previousLevel=game.level;
                key(choice < 0 ? VK_RETURN : '1' + choice);
                if(game.phase!=Phase::Playing||game.level!=previousLevel+1)
                    throw std::runtime_error("MFC upgrade selection failed");
                continue;
            }
            if(game.phase!=Phase::Playing)throw std::runtime_error("unexpected phase in natural run");
            if(game.stage==Stage::Boss)game.selectWeapon(1);else game.selectWeapon(2);
            game.update(campaignInput(game));
            if(!sectorCaptured&&game.phase==Phase::Playing&&game.stageTime>2.5f) {
                capture("21-level-"+std::to_string(game.level));sectorCaptured=true;
            }
        }
        report<<"Natural roguelike progress: level="<<game.level<<" health="<<game.health
              <<" kills="<<game.kills<<" credits="<<game.profile.credits<<" drafts="<<capturedUpgrades<<"\n";
        if(game.level<13)throw std::runtime_error("ordinary-input roguelike pilot did not complete three full cycles");
        report<<"PASS natural roguelike: 12 sectors, three bosses, evasion and MFC upgrade choices\n";

        // Dejamos caer la última formación para que el propio juego genere los premios.
        // Así se ve la misma pantalla que alcanzaría un jugador con ese equipo.
        origin = "fixture: equipped modules at the end of a formation";
        auto finishWithEquipment = [&](int shieldLevel, int engineLevel) {
            game.startRun(0x730u);
            game.equipment = {{{ModuleType::Armour, shieldLevel},
                               {ModuleType::Damage, Game3D::MaxModuleTier},
                               {ModuleType::Engine, engineLevel}}};
            for (auto& enemy : game.enemies) enemy.alive = false;
            game.update({});
            if (game.phase != Phase::Upgrade) throw std::runtime_error("fixture did not reach upgrade screen");
        };
        finishWithEquipment(2, 4);
        if (game.offers[1] == ModuleType::None || game.offers[2] != ModuleType::None)
            throw std::runtime_error("expected two available upgrades");
        capture("22-two-equipped-offers");
        const int keptLevel=game.level,keptCredits=game.profile.credits;
        const float keptHealth=game.health;
        const auto keptEquipment=game.equipment;
        key(VK_SPACE);
        if(game.phase!=Phase::Playing||game.level!=keptLevel+1||game.profile.credits!=keptCredits||game.health!=keptHealth)
            throw std::runtime_error("Space did not preserve equipment and continue");
        for(int slot=0;slot<3;++slot)
            if(game.equipment[slot].type!=keptEquipment[slot].type||game.equipment[slot].tier!=keptEquipment[slot].tier)
                throw std::runtime_error("Space replaced an equipped module");
        report<<"PASS MFC draft Space: preserves health, credits and three equipment slots\n";

        finishWithEquipment(Game3D::MaxModuleTier - 1, Game3D::MaxModuleTier);
        if (game.offers[0] != ModuleType::Armour || game.offers[1] != ModuleType::None)
            throw std::runtime_error("only the installed shield should be offered");
        capture("23-last-shield-upgrade");
        key('3');
        key('X');
        if (game.phase != Phase::Upgrade || game.equipment[0].tier != Game3D::MaxModuleTier - 1)
            throw std::runtime_error("an unavailable shortcut altered the loadout");
        const auto card = ui::upgradeCard(0, 1);
        clickHud(card.x + card.w / 2, card.y + card.h / 2);
        if (game.phase != Phase::Playing || game.equipment[0].type != ModuleType::Armour ||
            game.equipment[0].tier != Game3D::MaxModuleTier || game.equipment[1].type != ModuleType::Damage ||
            game.equipment[2].type != ModuleType::Engine)
            throw std::runtime_error("click did not upgrade the shield in its original slot");

        finishWithEquipment(Game3D::MaxModuleTier, Game3D::MaxModuleTier);
        if (std::any_of(game.offers.begin(), game.offers.end(), [](ModuleType type) { return type != ModuleType::None; }))
            throw std::runtime_error("maxed equipment still offers a card");
        capture("24-maxed-equipment");
        clickHud(card.x + card.w / 2, card.y + card.h / 2);
        if (game.phase != Phase::Upgrade) throw std::runtime_error("click selected an invisible card");
        const int currentLevel = game.level;
        key(VK_RETURN);
        if (game.phase != Phase::Playing || game.level != currentLevel + 1)
            throw std::runtime_error("Enter did not continue with maxed equipment");
        report << "PASS permanent slots: two, one and zero visible choices; shield stays fitted; Enter continues\n";

        origin="ordinary-input combat after starting a fresh run";
        game.startRun(0xAAu);game.selectWeapon(2);
        for(int i=0;i<200;++i){game.update(campaignInput(game));game.advanceUi(Game3D::Step);}
        capture("30-final-combat");capture("31-final-combat-4x3",1024,768);
        origin="fixture: original model geometry gallery";
        capture("32-original-geometry",1280,720,true,.3f);
        capture("33-original-geometry-side",1280,720,true,1.1f);

        const auto profileTest=folder/L"profile-test.v1";
        game.profile.credits=345;game.profile.unlockedSkins|=3;game.profile.selectedSkins[0]=1;
        game.profile.bestLevel=12;game.bestScore=9876;
        Game3D settingsProfile = game;
        settingsProfile.profile.setAudio({20, 80, true});
        settingsProfile.profile.difficulty = Difficulty::Hard;
        if(!saveRogueProfile(settingsProfile,profileTest))throw std::runtime_error("profile save failed");
        Game3D loaded;
        if(!loadRogueProfile(loaded,profileTest)||loaded.profile.credits!=345||loaded.profile.selectedSkins[0]!=1
           ||loaded.profile.bestLevel!=12||loaded.bestScore!=9876)throw std::runtime_error("profile roundtrip failed");
        const auto& restored = loaded.profile.audio;
        if (restored.music != 20 || restored.effects != 80 || !restored.muted ||
            loaded.profile.difficulty != Difficulty::Hard)
            throw std::runtime_error("settings did not survive a restart");

        // Reproduce el archivo de la demo anterior con créditos y una pintura ganada.
        const std::string legacyPayload = "543 3 9 10 2 1 111 6543 1 0 0";
        {
            std::ofstream legacy(profileTest, std::ios::binary | std::ios::trunc);
            legacy << "GALAGA_ROGUE_PROFILE_1\n" << legacyPayload << '\n' << profileChecksum(legacyPayload) << '\n';
        }
        if (!loadRogueProfile(loaded, profileTest) || loaded.profile.credits != 543 ||
            loaded.profile.selectedSkins[0] != 1 || loaded.bestScore != 6543 ||
            restored.music != 100 || restored.effects != 100 || restored.muted ||
            loaded.profile.difficulty != Difficulty::Normal)
            throw std::runtime_error("legacy profile lost progress or received incorrect defaults");
        report << "PASS independent volume levels, mute and difficulty survive restart; prior profiles keep progress\n";
        {std::ofstream corrupt(profileTest,std::ios::binary|std::ios::trunc);corrupt<<"corrupt data";}
        Game3D clean;
        if(loadRogueProfile(clean,profileTest)||clean.profile.credits!=120)throw std::runtime_error("corrupt profile changed default state");
        report<<"PASS profile persistence roundtrip and corrupt-save fallback; production profile untouched\n";

        origin="natural idle run: no injected damage or defeat state";
        game.startRun(0xBADu);
        for(int i=0;i<60*180&&game.phase==Phase::Playing;++i)game.update({});
        if(game.phase!=Phase::Defeat||game.health>0)throw std::runtime_error("idle pilot did not naturally lose the run");
        capture("34-natural-defeat");
        key('R');if(game.phase!=Phase::Playing||!game.rogueMode||game.level!=1)throw std::runtime_error("roguelike restart failed");
        for(int i=0;i<180;++i)game.update({});
        target(1280,720);
        const auto start=std::chrono::steady_clock::now();
        for(int frame=0;frame<60;++frame){gameRenderer.draw(game,1280,720);glFinish();}
        report<<"Average render (60 frames, 1280x720): "
              <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/60<<" ms\n";
        if(gameRenderer.uploadCount()!=uploads||!gameRenderer.verifyGpu(report)||glGetError()!=GL_NO_ERROR)
            throw std::runtime_error("GPU buffers changed or GL error after repeated frames");
        report<<"PASS MFC controls: ships, hangar, slots, start, pause, focus, menu and restart\n";
        game.returnToMenu();ClearGameInput();cleanup();return true;
    } catch(const std::exception& e) {report<<"FAIL "<<e.what()<<"\n";}
    cleanup();return false;
}
