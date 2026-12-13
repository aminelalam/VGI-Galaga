#include "pch.h"
#include "Renderer3D.h"
#include "GameCamera3D.h"
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
namespace galaga {
namespace {
GLuint compileFile(GLenum type, const wchar_t* name) {
    const auto path = Renderer2D::executableDirectory() / L"shaders" / name;
    std::ifstream input(path, std::ios::binary);
    std::string source((std::istreambuf_iterator<char>(input)), {});
    if (source.empty()) {
        throw std::runtime_error("Falta un shader Galaga3D junto al ejecutable.");
    }
    const char* p = source.c_str();
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &p, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096]{};
        glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
        glDeleteShader(sh);
        throw std::runtime_error(log);
    }
    return sh;
}
GLuint linkFiles(const wchar_t* vertexFile, const wchar_t* fragmentFile) {
    GLuint vs = 0, fs = 0, linked = 0;
    try {
        vs = compileFile(GL_VERTEX_SHADER, vertexFile);
        fs = compileFile(GL_FRAGMENT_SHADER, fragmentFile);
        linked = glCreateProgram();
        glAttachShader(linked, vs);
        glAttachShader(linked, fs);
        glLinkProgram(linked);
        GLint ok = 0;
        glGetProgramiv(linked, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[4096]{};
            glGetProgramInfoLog(linked, sizeof(log), nullptr, log);
            throw std::runtime_error(log);
        }
    } catch (...) {
        if (linked) {
            glDeleteProgram(linked);
        }
        if (vs) {
            glDeleteShader(vs);
        }
        if (fs) {
            glDeleteShader(fs);
        }
        throw;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return linked;
}
glm::mat4 transform(glm::vec3 position, glm::vec3 scale = glm::vec3(1), float angle = 0) {
    // Column vectors: scale locally, rotate locally, translate in world space.
    return glm::translate(glm::mat4(1), position) * glm::rotate(glm::mat4(1), angle, glm::vec3(0, 0, 1)) *
           glm::scale(glm::mat4(1), scale);
}
struct Paint {
    glm::vec3 primary, accent;
};
Paint paintFor(int skin) {
    static const Paint paints[] = {{{1, 1, 1}, {0.12f, 0.8f, 1}},
                                   {{0.08f, 0.82f, 1}, {0.82f, 1, 1}},
                                   {{1, 0.12f, 0.27f}, {1, 0.72f, 0.22f}},
                                   {{0.10f, 0.92f, 0.42f}, {0.65f, 1, 0.87f}},
                                   {{0.48f, 0.23f, 0.92f}, {0.2f, 0.9f, 1}},
                                   {{1, 0.55f, 0.08f}, {1, 0.91f, 0.45f}},
                                   {{0.76f, 0.92f, 1}, {0.12f, 0.43f, 0.76f}},
                                   {{0.15f, 0.19f, 0.27f}, {1, 0.72f, 0.18f}},
                                   {{0.94f, 0.08f, 0.73f}, {0.3f, 0.55f, 1}}};
    return paints[std::clamp(skin, 0, Game3D::SkinCount - 1)];
}
glm::vec3 sectorColor(const Game3D& game) {
    static const glm::vec3 colors[] = {
        {0.1f, 0.73f, 1.0f}, {0.72f, 0.3f, 1.0f}, {1.0f, 0.55f, 0.12f}, {0.12f, 1.0f, 0.63f}};
    return colors[((std::max(1, game.level) - 1) / 4) % 4];
}
int shipSkin(const Game3D& game, int ship) {
    const int selected = game.profile.selectedSkins[std::clamp(ship, 0, 2)];
    return game.skinUnlocked(selected) ? selected : 0;
}
}
void Renderer3D::initialize() {
    if (!GLEW_VERSION_3_3) {
        throw std::runtime_error("Se necesita OpenGL 3.3. Usa build-demo.cmd -SoftwareRenderer para preparar "
                                 "el motor por software.");
    }
    GLint supportedSamples = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &supportedSamples);
    sampleCount = std::min(4, supportedSamples);
    try {
        program = linkFiles(L"galaga3d.vert", L"galaga3d.frag");
        waveProgram = linkFiles(L"shockfront.vert", L"shockfront.frag");
        waveViewProjection = glGetUniformLocation(waveProgram, "viewProjection");
        waveCenter = glGetUniformLocation(waveProgram, "center");
        waveEye = glGetUniformLocation(waveProgram, "eye");
        waveParams = glGetUniformLocation(waveProgram, "wave");
        waveLimits = glGetUniformLocation(waveProgram, "latitudes");
        waveGrid = glGetUniformLocation(waveProgram, "grid");
        glGenVertexArrays(1, &waveVao);
        glBindVertexArray(waveVao);
        glBindVertexArray(0);
        auto uniform = [&](const char* name) {
            int loc = glGetUniformLocation(program, name);
            if (loc < 0) {
                throw std::runtime_error(std::string("Uniform no activo: ") + name);
            }
            return loc;
        };
        modelLocation = uniform("model");
        viewLocation = uniform("view");
        projectionLocation = uniform("projection");
        normalLocation = uniform("normalMatrix");
        tintLocation = uniform("tint");
        eyeLocation = uniform("eye");
        emissionLocation = uniform("material.emission");
        ambientLocation = uniform("material.ambient");
        diffuseLocation = uniform("material.diffuse");
        specularLocation = uniform("material.specular");
        shininessLocation = uniform("material.shininess");
        lightPositionLocation = uniform("light.position");
        lightDiffuseLocation = uniform("light.diffuse");
        lightSpecularLocation = uniform("light.specular");
        ambientLightLocation = uniform("ambientLight");
        pulsePositionLocation = uniform("pulsePosition");
        pulseLightLocation = uniform("pulseLight");
        cockpitThrustLocation = uniform("cockpitThrust");
        wingAngleLocation = uniform("wingAngle");
        skinColorLocation = uniform("skinColor");
        skinAccentLocation = uniform("skinAccent");
        skinAmountLocation = uniform("skinAmount");
        skinPatternLocation = uniform("skinPattern");
        models.initialize(Renderer2D::executableDirectory() / L"Recursos_Galaga3D" / L"modelos");
        particles.initialize();
        hud.initialize();
    } catch (...) {
        release();
        throw;
    }
}
void Renderer3D::releaseSmoothTarget() {
    if (smoothTarget) {
        glDeleteFramebuffers(1, &smoothTarget);
    }
    if (smoothColor) {
        glDeleteRenderbuffers(1, &smoothColor);
    }
    if (smoothDepth) {
        glDeleteRenderbuffers(1, &smoothDepth);
    }
    smoothTarget = smoothColor = smoothDepth = 0;
}

int Renderer3D::beginSmoothFrame(int width, int height) {
    if (sampleCount < 2) {
        return -1;
    }
    GLint destination = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &destination);
    if (width != targetWidth || height != targetHeight) {
        releaseSmoothTarget();
        targetWidth = width;
        targetHeight = height;
        GLint maxSize = 0;
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxSize);
        if (width > maxSize || height > maxSize) {
            return -1;
        }
        glGenFramebuffers(1, &smoothTarget);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smoothTarget);
        auto attach = [&](GLuint& buffer, GLenum format, GLenum attachment) {
            glGenRenderbuffers(1, &buffer);
            glBindRenderbuffer(GL_RENDERBUFFER, buffer);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, sampleCount, format, width, height);
            glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, attachment, GL_RENDERBUFFER, buffer);
        };
        attach(smoothColor, GL_RGBA8, GL_COLOR_ATTACHMENT0);
        attach(smoothDepth, GL_DEPTH_COMPONENT24, GL_DEPTH_ATTACHMENT);
        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, destination);
            releaseSmoothTarget();
            return -1;
        }
    }
    if (!smoothTarget) {
        return -1;
    }
    glEnable(GL_MULTISAMPLE);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smoothTarget);
    return destination;
}

void Renderer3D::finishSmoothFrame(int destination) {
    if (destination < 0) {
        return;
    }
    GLint previousRead = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousRead);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, smoothTarget);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, destination);
    // En pantalla solo se presenta el color. Las capturas también miden la
    // profundidad de las mallas en su propio buffer de 24 bits.
    const GLbitfield mask = GL_COLOR_BUFFER_BIT | (destination ? GL_DEPTH_BUFFER_BIT : 0);
    glBlitFramebuffer(0, 0, targetWidth, targetHeight, 0, 0, targetWidth, targetHeight, mask, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previousRead);
}

void Renderer3D::release() {
    releaseSmoothTarget();
    targetWidth = targetHeight = 0;
    hud.release();
    particles.release();
    models.release();
    if (waveVao) {
        glDeleteVertexArrays(1, &waveVao);
    }
    if (waveProgram) {
        glDeleteProgram(waveProgram);
    }
    if (program) {
        glDeleteProgram(program);
    }
    waveVao = waveProgram = program = 0;
}
void Renderer3D::begin3D() {
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glUseProgram(program);
    draws = 0;
    glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(eyeLocation, 1, glm::value_ptr(eye));
    // One directional source, using the material/light uniforms from GL-6.
    glUniform4f(lightPositionLocation, -0.45f, -0.7f, 1.1f, 0.0f);
    glUniform3f(lightDiffuseLocation, 1.0f, 1.0f, 1.0f);
    glUniform3f(lightSpecularLocation, 1.0f, 1.0f, 1.0f);
    glUniform3f(ambientLightLocation, 1.0f, 1.0f, 1.0f);
    glUniform4f(pulseLightLocation, 0.0f, 0.0f, 0.0f, 0.0f);
    glUniform1f(skinAmountLocation, 0.0f);
    glUniform1i(skinPatternLocation, 0);
}
void Renderer3D::camera(bool menu, float playerX, float playerZ, bool cockpit) {
    const auto frame = camera3d::base(menu, playerX, playerZ, cockpit);
    eye = frame.eye;
    view = frame.view;
    projection = frame.projection;
}
void Renderer3D::instance(
    const Mesh3D& mesh, const glm::mat4& model, glm::vec4 tint, float emission, int skin) {
    // No vertex uploads here. The same VAO/VBO is reused by every instance.
    const glm::mat3 normal = glm::transpose(glm::inverse(glm::mat3(model)));
    glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(normalLocation, 1, GL_FALSE, glm::value_ptr(normal));
    glUniform4fv(tintLocation, 1, glm::value_ptr(tint));
    const float emissive = std::clamp(emission, 0.0f, 1.0f);
    const float reflected = 1.0f - emissive;
    glUniform3f(emissionLocation, emissive, emissive, emissive);
    glUniform3f(ambientLocation, 0.37f * reflected, 0.37f * reflected, 0.37f * reflected);
    glUniform3f(diffuseLocation, 0.63f * reflected, 0.63f * reflected, 0.63f * reflected);
    glUniform3f(specularLocation, 0.16f * reflected, 0.16f * reflected, 0.16f * reflected);
    glUniform1f(shininessLocation, 32.0f);
    const Paint paint = paintFor(skin);
    glUniform3fv(skinColorLocation, 1, glm::value_ptr(paint.primary));
    glUniform3fv(skinAccentLocation, 1, glm::value_ptr(paint.accent));
    glUniform1f(skinAmountLocation, skin > 0 ? 1.0f : 0.0f);
    glUniform1i(skinPatternLocation, skin);
    mesh.draw();
    ++draws;
}
Vec2 Renderer3D::projectToHud(const Game3D& game, FlightVector point) {
    return camera3d::projectToHud(camera3d::scene(game), point);
}

void Renderer3D::drawWave(const Game3D& g) {
    if (!g.orbitalFight() || g.bossWave.phase == BossWavePhase::Rest) {
        return;
    }
    const auto& wave = g.bossWave;
    const auto& boss = g.enemies.front();
    const bool warning = wave.phase == BossWavePhase::Warning;
    const bool belt = wave.pattern == BossWavePattern::EquatorialBelt;
    const float charge = std::clamp(wave.age / BossWave::WarningTime, 0.0f, 1.0f);
    float radius = wave.radius;
    float strength = std::clamp((BossWave::EndRadius - radius) / 1.2f, 0.0f, 1.0f);
    if (warning) {
        radius = BossWave::StartRadius + 0.5f * (1.0f - charge);
        strength = 0.32f + 0.68f * charge;
    }
    constexpr int slices = 160, bands = 32;
    glUseProgram(waveProgram);
    const glm::mat4 vp = projection * view;
    glUniformMatrix4fv(waveViewProjection, 1, GL_FALSE, glm::value_ptr(vp));
    glUniform3f(waveCenter, boss.pos.x, boss.pos.y, boss.z);
    glUniform3fv(waveEye, 1, glm::value_ptr(eye));
    glUniform4f(waveParams, radius, g.time, strength, belt ? 0.0f : 1.0f);
    glUniform2i(waveGrid, slices, bands);
    glBindVertexArray(waveVao);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    auto patch = [&](float low, float high) {
        glUniform2f(waveLimits, low, high);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 2 * (slices + 1), bands);
        ++draws;
    };
    const float edge = wave.edgeLatitude();
    if (belt) {
        patch(-edge, edge);
    } else {
        patch(-BossOrbit::MaxElevation, -edge);
        patch(edge, BossOrbit::MaxElevation);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glBindVertexArray(0);
    glUseProgram(0);
}
void Renderer3D::draw(const Game3D& g, int width, int height) {
    if (width <= 0 || height <= 0 || !program) {
        return;
    }
    const int destination = beginSmoothFrame(width, height);
    const bool cockpit = g.cockpitView();
    const bool presentation = isBaseScreen(g.phase);
    const glm::vec3 accent = sectorColor(g);
    const auto frame = camera3d::scene(g);
    const bool orbitalSky = g.usesOrbit() && (g.phase == Phase::Playing || g.phase == Phase::Paused);
    hud.background(g, width, height, orbitalSky ? &frame : nullptr);
    eye = frame.eye;
    view = frame.view;
    projection = frame.projection;
    const auto& shipOrientation = frame.shipOrientation;
    begin3D();
    if (!presentation && g.orbitalFight() && g.bossWave.phase != BossWavePhase::Rest) {
        const auto& wave = g.bossWave;
        const auto& boss = g.enemies.front();
        const bool charging = wave.phase == BossWavePhase::Warning;
        const bool belt = wave.pattern == BossWavePattern::EquatorialBelt;
        const float edge = wave.edgeLatitude();
        float latitude;
        if (belt) {
            latitude = std::clamp(g.orbit.elevation, -edge, edge);
        } else {
            latitude = std::copysign(std::max(std::abs(g.orbit.elevation), edge), g.orbit.elevation);
        }
        const float radius = charging ? 3.6f : wave.radius;
        const float horizontal = radius * std::cos(latitude);
        const glm::vec3 origin{boss.pos.x + horizontal * std::sin(g.orbit.azimuth),
                               boss.pos.y - horizontal * std::cos(g.orbit.azimuth),
                               boss.z + radius * std::sin(latitude)};
        // Una fuente representa la zona del frente más cercana a la nave.
        // Sigue el alcance del pulso y queda en la banda de latitudes que emite.
        const float charge = std::clamp(wave.age / BossWave::WarningTime, 0.0f, 1.0f);
        const float intensity =
            charging ? 0.22f + 0.57f * charge
                     : 0.8f * std::clamp((BossWave::EndRadius - wave.radius) / 2.0f, 0.0f, 1.0f);
        const glm::vec3 color = belt ? glm::vec3(1.0f, 0.54f, 0.24f) : glm::vec3(0.69f, 0.49f, 1.0f);
        glUniform3fv(pulsePositionLocation, 1, glm::value_ptr(origin));
        glUniform4f(pulseLightLocation, color.r, color.g, color.b, intensity);
    }
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    if (g.phase == Phase::Menu) {
        // La portada enmarca la malla de la nave activa. Conserva su pintura
        // y cambia de silueta cuando el piloto regresa con otro modelo elegido.
        auto model = transform({2.6f, 0.08f + 0.05f * std::sin(g.uiTime), 0});
        model = glm::rotate(model, glm::radians(-28.0f), glm::vec3(1, 0, 0));
        model = glm::rotate(model, 0.32f + 0.13f * std::sin(g.uiTime * 0.46f), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(-29.0f), glm::vec3(0, 0, 1));
        model = glm::scale(model, glm::vec3(2.65f));
        instance(models.ships[g.selectedShip], model, glm::vec4(1), 0.0f, g.currentSkin());
    } else if (g.phase == Phase::ShipSelect) {
        for (int i = 0; i < 3; ++i) {
            glm::mat4 model = glm::translate(glm::mat4(1), glm::vec3((i - 1) * 3.0f, -0.05f, 0));
            model = glm::rotate(model, glm::radians(-18.0f), glm::vec3(1, 0, 0));
            const float turn = i == g.selectedShip ? 20.0f + std::sin(g.uiTime * 0.6f) * 6.0f : -12.0f;
            model = glm::rotate(model, glm::radians(turn), glm::vec3(0, 1, 0));
            model = glm::scale(model, glm::vec3(1.2f));
            instance(models.ships[i], model, glm::vec4(1), 0.0f, shipSkin(g, i));
        }
    } else if (g.phase == Phase::Hangar) {
        auto model =
            glm::translate(glm::mat4(1), glm::vec3(-2.7f, -0.05f + std::sin(g.uiTime * 0.8f) * 0.035f, 0));
        model = glm::rotate(model, glm::radians(-18.0f), glm::vec3(1, 0, 0));
        model = glm::rotate(model, 0.22f + std::sin(g.uiTime * 0.38f) * 0.25f, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(2.25f));
        instance(models.ships[std::clamp(g.selectedShip, 0, 2)], model, glm::vec4(1), 0.0f, g.currentSkin());
    } else if (!presentation) {
        // Real geometry with perspective, occlusion and parallax, kept outside
        // the combat corridor. The moving stars establish forward travel.
        const float travel = std::fmod(g.time * 3.0f, 165.0f);
        const glm::vec4 starTint(glm::mix(glm::vec3(0.75f, 0.86f, 1.0f), accent, 0.28f), 1);
        instance(models.stars, transform({0, -travel, 0}), starTint, 1.0f);
        instance(models.stars, transform({0, 165.0f - travel, 0}), starTint, 1.0f);
        // Los materiales del planeta y la estación son oscuros. El relleno
        // deja visibles los relieves laterales incluso en un proyector.
        const auto sceneryTint = glm::vec3(1.65f, 2.0f, 2.15f) * glm::mix(glm::vec3(1.0f), accent, 0.15f);
        glm::mat4 sceneryModel(1);
        if (g.formationOrbit()) {
            // En el pasillo bastaba con apartar las rocas hacia los lados.
            // Desde atrás también han de quedar fuera del recorrido de la cámara.
            const auto block = Game3D::FormationCenter;
            const glm::vec3 center(block.x, block.y, block.z);
            sceneryModel = glm::translate(sceneryModel, center);
            sceneryModel = glm::scale(sceneryModel, glm::vec3(2.6f));
            sceneryModel = glm::translate(sceneryModel, -center);
        }
        instance(models.scenery, sceneryModel, glm::vec4(sceneryTint, 1), 0.3f);
        // La carga abre las alas y la descarga las devuelve a la posición de reposo.
        float wingAngle = 0.0f;
        if (g.orbitalFight()) {
            const auto& wave = g.bossWave;
            if (wave.phase == BossWavePhase::Warning) {
                wingAngle = glm::smoothstep(0.0f, BossWave::WarningTime, wave.age);
            } else if (wave.phase == BossWavePhase::Expanding) {
                wingAngle = 1.0f - glm::smoothstep(0.0f, 0.38f, wave.age);
            }
        }
        glUniform1f(wingAngleLocation, glm::radians(19.0f) * wingAngle);
        for (const auto& e : g.enemies) {
            if (e.alive && e.timer >= 0) {
                auto model = transform({e.pos.x, e.pos.y, e.z});
                if (e.type == 2) {
                    const glm::vec3 velocity(e.velocityX, e.velocityY, e.velocityZ);
                    if (e.phase == EnemyPhase::Entering && glm::length(velocity) > 0.05f) {
                        model *= glm::toMat4(glm::rotation(glm::vec3(0, -1, 0), glm::normalize(velocity)));
                    } else {
                        model = glm::rotate(model, glm::radians(18.0f), glm::vec3(1, 0, 0));
                    }
                } else {
                    // El morro del OBJ mira a −Y. Las columnas de la matriz llevan
                    // sus tres ejes al mundo, incluido el techo de un casco invertido.
                    const glm::vec3 nose(e.forward.x, e.forward.y, e.forward.z);
                    const glm::vec3 roof(e.hullUp.x, e.hullUp.y, e.hullUp.z);
                    model *= glm::mat4(glm::mat3(glm::cross(roof, nose), -nose, roof));
                }
                model =
                    glm::rotate(model, std::clamp(e.velocityX * 0.025f, -0.32f, 0.32f), glm::vec3(0, 1, 0));
                model = glm::scale(model, glm::vec3(e.type == 2 ? Game3D::BossScale : Game3D::EnemyScale));
                const bool warning = e.phase == EnemyPhase::Warning;
                const float warningPulse = warning ? 0.5f - 0.5f * std::cos(e.timer * 15.707963f) : 0.0f;
                const bool distant = glm::distance(eye, glm::vec3(e.pos.x, e.pos.y, e.z)) > 18.0f;
                const auto& mesh = e.type < 2 && distant ? models.distantEnemies[e.type]
                                                         : models.enemies[std::clamp(e.type, 0, 2)];
                // Signal the attack on the actual hull, without a target marker.
                const glm::vec4 warningTint(1.0f + 0.6f * warningPulse, 1.0f + 0.4f * warningPulse,
                                            1.0f - 0.55f * warningPulse, 1);
                if (e.hitFlash > 0) {
                    instance(mesh, model, glm::vec4(1.5f), 0.65f);
                } else {
                    float glow = 0.0f;
                    if (warning) {
                        glow = 0.2f + 0.55f * warningPulse;
                    }
                    instance(mesh, model, warningTint, glow);
                }
            }
        }
        glUniform1f(wingAngleLocation, 0.0f);
        for (const auto& b : g.bullets) {
            if (b.alive) {
                auto model = transform({b.pos.x, b.pos.y, b.z});
                const glm::vec3 direction =
                    glm::normalize(glm::vec3(b.velocityX, b.forwardSpeed(), b.velocityZ));
                model *= glm::toMat4(glm::rotation(glm::vec3(0, 1, 0), direction));
                glm::vec3 size(1.6f, 1.4f, 1.6f);
                glm::vec4 tint(1.0f);
                if (b.kind == static_cast<int>(Weapon::Missile)) {
                    size = {2.4f, 2.0f, 2.4f};
                    tint = {0.8f, 1.0f, 0.5f, 1.0f};
                }
                model = glm::scale(model, size);
                instance(b.ally ? models.shot : models.enemyShot, model, tint, 1.0f);
            }
        }
        for (const auto& obstacle : g.obstacles) {
            if (obstacle.alive) {
                auto model = transform({obstacle.pos.x, obstacle.pos.y, obstacle.z});
                model = glm::rotate(model, g.time * 0.16f + float(obstacle.id),
                                    glm::normalize(glm::vec3(1, 0.5f, 0.3f)));
                model = glm::scale(model, glm::vec3(obstacle.radius));
                // A modest fill keeps approaching hazards readable against space.
                instance(models.asteroid, model, glm::vec4(1), 0.12f);
            }
        }
        if (cockpit) {
            const float thrust = g.phase == Phase::Playing && g.respawn == 0 ? g.lateralThrust : 0.0f;
            glUniform1f(cockpitThrustLocation, thrust);
            instance(models.cockpit, transform({g.player.x, g.player.y, g.playerZ}) * shipOrientation);
            glUniform1f(cockpitThrustLocation, 0.0f);
        } else if (g.respawn == 0 && (g.rogueMode ? g.health > 0 : g.lives > 0)) {
            auto model = transform({g.player.x, g.player.y, g.playerZ}) * shipOrientation;
            if (g.usesOrbit()) {
                // La vibración pertenece al casco dibujado. Cámara, cañón y colisiones usan la pose de vuelo.
                const float thrust = std::max(std::abs(g.lateralThrust),
                                              std::hypot(g.flightVelocity.y, g.flightVelocity.z) / 6.0f);
                const float turn = std::hypot(g.orbitVelocity.x, g.orbitVelocity.y) / Game3D::OrbitTurnSpeed;
                const float amplitude = std::clamp(std::max(thrust, turn), 0.0f, 1.0f);
                model = glm::translate(model, glm::vec3(0, 0, 0.009f * amplitude * std::sin(g.time * 31.0f)));
                model = glm::rotate(model, 0.004f * amplitude * std::sin(g.time * 43.0f), glm::vec3(0, 1, 0));
            } else {
                const float vx = (g.player.x - g.previousPlayer.x) / Game3D::Step;
                const float vz = (g.playerZ - g.previousPlayerZ) / Game3D::Step;
                model = glm::rotate(model, std::clamp(-vx * 0.045f, -0.27f, 0.27f), glm::vec3(0, 1, 0));
                model = glm::rotate(model, std::clamp(vz * 0.035f, -0.21f, 0.21f), glm::vec3(1, 0, 0));
            }
            instance(models.ships[g.selectedShip], model, glm::vec4(1),
                     g.invulnerable > 0 ? 0.15f + 0.12f * std::sin(g.time * 15) : 0.0f, g.currentSkin());
        }
    }
    glBindVertexArray(0);
    if (!presentation && !wireframeMode) {
        drawWave(g);
    }
    if (!wireframeMode) {
        particles.draw(g, view, projection, accent, paintFor(g.currentSkin()).accent);
    }
    Vec2 sight{};
    const Enemy* aligned = nullptr;
    if (g.sightAim() && g.phase == Phase::Playing && g.stage != Stage::Evasion) {
        FlightVector point{};
        aligned = g.pointerTarget(point);
        sight = camera3d::projectToHud(frame, point);
    } else if (g.formationOrbit() && g.phase == Phase::Playing) {
        const auto axes = g.shipAxes();
        aligned = g.aimTarget(0.0f);
        // Proyectamos la línea real de fuego a la profundidad del blanco o,
        // si el espacio está libre, al plano que pasa por el centro del bloque.
        const float depth = aligned ? axes.toLocal(aligned->pos.x - g.player.x, aligned->pos.y - g.player.y,
                                                   aligned->z - g.playerZ)
                                          .y
                                    : g.orbit.radius;
        const auto offset = axes.toWorld(0, depth, 0);
        const auto clip = projection * view *
                          glm::vec4(g.player.x + offset.x, g.player.y + offset.y, g.playerZ + offset.z, 1);
        sight = {(1.0f + clip.x / clip.w) * 640.0f, (1.0f - clip.y / clip.w) * 360.0f};
    }
    hud.overlay(g, width, height, sight, aligned, frame);
    finishSmoothFrame(destination);
}
bool Renderer3D::orbitInFrame(const Game3D& game) const {
    if (!game.usesOrbit()) {
        return false;
    }
    const auto& boss = game.enemies.front();
    const auto position = [&](float x, float y, float z) {
        return projection * view * glm::vec4(x, y, z, 1);
    };
    const auto center = Game3D::FormationCenter;
    const auto target = game.formationOrbit() ? position(center.x, center.y, center.z)
                                              : position(boss.pos.x, boss.pos.y, boss.z);
    const auto pilot = position(game.player.x, game.player.y, game.playerZ);
    if (game.formationOrbit()) {
        return target.w > 0 && pilot.w > 0 && std::abs(target.x / target.w) < 0.94f &&
               std::abs(target.y / target.w) < 0.94f && std::abs(pilot.x / pilot.w) < 0.94f &&
               std::abs(pilot.y / pilot.w) < 0.94f;
    }
    return target.w > 0 && pilot.w > 0 && std::abs(target.x / target.w) < 0.015f &&
           std::abs(target.y / target.w) < 0.015f && std::abs(pilot.x / pilot.w) < 0.05f &&
           pilot.y / pilot.w > -0.9f && pilot.y / pilot.w < -0.15f;
}

bool Renderer3D::verifyGpu(std::ostream& report) const {
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    bool ok = linked && models.verifyGpu() && particles.valid() &&
              models.uploadCount() == ModelLibrary::MeshCount && modelLocation >= 0 && viewLocation >= 0 &&
              projectionLocation >= 0;
    report
        << (ok ? "PASS " : "FAIL ") << "3D GPU meshes: " << models.uploadCount() << " static uploads, "
        << models.vertexCount() / 3
        << " triangles; static VBO/EBO, VAO attributes 0/1/2/3/4/5; model/view/projection uniforms active\n";
    report << (particles.valid() ? "PASS " : "FAIL ") << "particle pool: " << particles.lastCount() << " / "
           << ParticleRenderer::Capacity
           << " points; one dynamic VBO pass; additive blending and depth-tested halos\n";
    const bool waveReady = waveProgram && glIsVertexArray(waveVao) && waveViewProjection >= 0 &&
                           waveCenter >= 0 && waveEye >= 0 && waveParams >= 0 && waveLimits >= 0 &&
                           waveGrid >= 0;
    const bool hudReady = hud.hasVertexArray();
    const auto meshArrays = models.uploadCount();
    report << (ok && hudReady && waveReady ? "PASS " : "FAIL ") << "game VAOs: "
           << meshArrays + unsigned(particles.valid()) + unsigned(hudReady) + unsigned(waveReady) << " ("
           << meshArrays << " static mesh, " << unsigned(particles.valid()) << " particle stream, "
           << unsigned(waveReady) << " shock front, " << unsigned(hudReady) << " shared background/HUD)\n";
    return ok && hudReady && waveReady;
}
bool Renderer3D::verifyLighting(std::ostream& report) {
    // The caller supplies a 64x64 RGBA8 framebuffer with a depth attachment.
    // Sample the +Z face of the existing cube under isolated GL-6 terms.
    camera(true);
    glViewport(0, 0, 64, 64);
    begin3D();
    instance(models.particle, glm::scale(glm::mat4(1), glm::vec3(3)));
    struct Sample {
        const char* name;
        float ambient, diffuse, specular, emission, lightZ, expected;
    };
    const Sample samples[] = {
        {"ambient", 0.25f, 0, 0, 0, 1, 0.25f},   {"Lambert front", 0, 0.5f, 0, 0, 1, 0.5f},
        {"unlit back", 0, 0.5f, 0.5f, 0, -1, 0}, {"Phong reflection", 0, 0, 0.4f, 0, 1, 0.4f},
        {"emissive", 0, 0, 0, 0.7f, -1, 0.7f},   {"additive terms", 0.2f, 0.3f, 0, 0.1f, 1, 0.6f}};
    const float base[] = {0.94f, 0.96f, 1.0f};
    bool correct = true;
    for (const auto& sample : samples) {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniform4f(lightPositionLocation, 0, 0, sample.lightZ, 0);
        glUniform3f(ambientLocation, sample.ambient, sample.ambient, sample.ambient);
        glUniform3f(diffuseLocation, sample.diffuse, sample.diffuse, sample.diffuse);
        glUniform3f(specularLocation, sample.specular, sample.specular, sample.specular);
        glUniform3f(emissionLocation, sample.emission, sample.emission, sample.emission);
        models.particle.draw();
        unsigned char pixel[4]{};
        glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        bool matches = true;
        for (int channel = 0; channel < 3; ++channel) {
            matches &= std::abs(float(pixel[channel]) - 255.0f * base[channel] * sample.expected) < 3.0f;
        }
        report << (matches ? "PASS " : "FAIL ") << "GL-6 shader term " << sample.name << "\n";
        correct &= matches;
    }
    // Aislamos la luz puntual sobre la misma cara. La muestra lejana debe
    // seguir la atenuación. Desde detrás, la fuente no incide sobre la cara.
    glUniform4f(lightPositionLocation, 0, 0, -1, 0);
    glUniform3f(ambientLocation, 0, 0, 0);
    glUniform3f(emissionLocation, 0, 0, 0);
    glUniform3f(diffuseLocation, 0.7f, 0.7f, 0.7f);
    glUniform3f(specularLocation, 0, 0, 0);
    glUniform4f(pulseLightLocation, 1.0f, 0.54f, 0.24f, 0.8f);
    const float faceZ = 3.0f * models.particle.maximum().z;
    const float sourceColor[]{1.0f, 0.54f, 0.24f};
    for (float gap : {2.0f, 7.0f, -2.0f}) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniform3f(pulsePositionLocation, 0.0f, 0.0f, faceZ + gap);
        models.particle.draw();
        unsigned char pixel[4]{};
        glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        const float intensity = gap > 0.0f ? 0.56f / (1.0f + 0.10f * gap + 0.035f * gap * gap) : 0.0f;
        bool matches = true;
        for (int channel = 0; channel < 3; ++channel) {
            matches &= std::abs(float(pixel[channel]) -
                                255.0f * base[channel] * sourceColor[channel] * intensity) < 3.0f;
        }
        report << (matches ? "PASS " : "FAIL ") << "GL-6 point light at Z offset " << gap << '\n';
        correct &= matches;
    }
    glUniform4f(pulseLightLocation, 0, 0, 0, 0);
    glBindVertexArray(0);
    return correct && glGetError() == GL_NO_ERROR;
}
bool Renderer3D::verifyFraming(const Game3D& game, std::ostream& report) {
    camera(false, game.player.x, game.playerZ, game.stage == Stage::Evasion);
    auto project = [&](glm::vec3 point) {
        const glm::vec4 clip = projection * view * glm::vec4(point, 1);
        return glm::vec2((clip.x / clip.w + 1) * 640, (1 - clip.y / clip.w) * 360);
    };
    float minimumWidth = 1280, formationLeft = 1280, formationRight = 0;
    bool readable = true;
    for (const auto& enemy : game.enemies) {
        if (!enemy.alive || (enemy.phase != EnemyPhase::Formation && enemy.phase != EnemyPhase::Warning)) {
            continue;
        }
        const glm::vec3 centre(enemy.pos.x, enemy.pos.y, enemy.z);
        const auto& mesh = models.enemies[std::clamp(enemy.type, 0, 2)];
        const float halfWidth = std::max(std::abs(mesh.minimum().x), std::abs(mesh.maximum().x)) *
                                (enemy.type == 2 ? Game3D::BossScale : Game3D::EnemyScale);
        const auto left = project(centre - glm::vec3(halfWidth, 0, 0));
        const auto right = project(centre + glm::vec3(halfWidth, 0, 0));
        const auto screen = project(centre);
        minimumWidth = std::min(minimumWidth, right.x - left.x);
        formationLeft = std::min(formationLeft, left.x);
        formationRight = std::max(formationRight, right.x);
        readable &= screen.y > 100 && screen.y < 654 && left.x > 20 && right.x < 1260;
    }
    const auto& ship = models.ships[game.selectedShip];
    if (game.stage != Stage::Evasion) {
        for (float x : {ship.minimum().x, ship.maximum().x}) {
            for (float y : {ship.minimum().y, ship.maximum().y}) {
                for (float z : {ship.minimum().z, ship.maximum().z}) {
                    const auto corner =
                        project(glm::vec3(game.player.x + x, game.player.y + y, game.playerZ + z));
                    readable &= corner.x > 12 && corner.x < 1268 && corner.y > 440 && corner.y < 680;
                }
            }
        }
    }
    readable &= minimumWidth >= 36;
    report << (readable ? "PASS " : "FAIL ") << "framing at player X=" << game.player.x
           << ", Z=" << game.playerZ;
    if (minimumWidth < 1280) {
        report << "; smallest stationary target " << minimumWidth << "px; formation width "
               << formationRight - formationLeft << "px\n";
    } else {
        report << "; cockpit or no stationary targets (image inspection required)\n";
    }
    return readable;
}
void Renderer3D::modelGallery(int width, int height, float angle, bool wireframe) {
    const int destination = beginSmoothFrame(width, height);
    Game3D gallery;
    gallery.phase = Phase::Playing;
    hud.background(gallery, width, height);
    camera(true);
    begin3D();
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    for (int i = 0; i < 6; ++i) {
        auto model = glm::translate(glm::mat4(1), glm::vec3((i % 3 - 1) * 3.4f, i < 3 ? 1.5f : -1.5f, 0));
        model = glm::rotate(model, glm::radians(-24.0f), glm::vec3(1, 0, 0));
        model = glm::rotate(model, angle, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(1.6f));
        instance(i < 3 ? models.ships[i] : models.enemies[i - 3], model);
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glBindVertexArray(0);
    glUseProgram(0);
    finishSmoothFrame(destination);
}
}
