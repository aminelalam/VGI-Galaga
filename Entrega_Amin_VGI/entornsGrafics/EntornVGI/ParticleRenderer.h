#pragma once
#include "Game3D.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <glm/gtc/type_ptr.hpp>

namespace galaga {

// Un pool acotado y una sola pasada. El render no consume el RNG de la partida.
class ParticleRenderer {
public:
    static constexpr std::size_t Capacity = 768;
    void initialize() {
        const char* vertex = R"(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec4 color;
layout(location=2) in float size;
uniform mat4 view;
uniform mat4 projection;
uniform float pointScale;
out vec4 particleColor;
void main() {
    vec4 clip = projection * view * vec4(position,1.0);
    gl_Position = clip;
    gl_PointSize = clamp(size * pointScale / max(clip.w,0.15),1.0,96.0);
    particleColor = color;
})";
        const char* fragment = R"(#version 330 core
in vec4 particleColor;
out vec4 outColor;
void main() {
    float radius = length(gl_PointCoord * 2.0 - 1.0);
    if(radius >= 1.0) discard;
    float halo = pow(1.0-radius,2.0);
    float core = exp(-radius*radius*18.0);
    outColor = vec4(particleColor.rgb * (0.48 + core),
                    particleColor.a * (halo * 0.7 + core * 0.55));
})";
        auto compile = [](GLenum type, const char* source) {
            GLuint shader = glCreateShader(type);
            glShaderSource(shader, 1, &source, nullptr);
            glCompileShader(shader);
            GLint valid = 0;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &valid);
            if (!valid) {
                char log[2048]{};
                glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
                glDeleteShader(shader);
                throw std::runtime_error(log);
            }
            return shader;
        };
        GLuint vs = 0, fs = 0;
        try {
            vs = compile(GL_VERTEX_SHADER, vertex);
            fs = compile(GL_FRAGMENT_SHADER, fragment);
            program = glCreateProgram();
            glAttachShader(program, vs); glAttachShader(program, fs);
            glLinkProgram(program);
            glDeleteShader(vs); vs = 0; glDeleteShader(fs); fs = 0;
            GLint linked = 0; glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (!linked) throw std::runtime_error("No se ha podido enlazar el shader de particulas.");
            viewLocation = glGetUniformLocation(program, "view");
            projectionLocation = glGetUniformLocation(program, "projection");
            scaleLocation = glGetUniformLocation(program, "pointScale");
            glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
            glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(points), nullptr, GL_STREAM_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), nullptr);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)(7 * sizeof(float)));
            glBindVertexArray(0);
        } catch (...) {
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            release();
            throw;
        }
    }

    void release() {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        if (program) glDeleteProgram(program);
        program = vao = vbo = 0;
        count = 0;
    }
    std::size_t lastCount() const { return count; }
    bool valid() const { return program && vao && vbo && glIsBuffer(vbo) && glIsVertexArray(vao); }

    void draw(const Game3D& game, const glm::mat4& view, const glm::mat4& projection,
              glm::vec3 accent, glm::vec3 engineColor) {
        count = 0;
        const bool presentation = isBaseScreen(game.phase);
        if (presentation) buildPresentation(game, accent);
        else buildWorld(game, accent, engineColor);
        if (!count || !program) return;
        GLint viewport[4]{}; glGetIntegerv(GL_VIEWPORT, viewport);
        glUseProgram(program);
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(scaleLocation, float(viewport[3]) * .5f);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(Point), points.data());
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDrawArrays(GL_POINTS, 0, GLsizei(count));
        glDisable(GL_BLEND); glDepthMask(GL_TRUE);
        glBindVertexArray(0); glUseProgram(0);
    }

private:
    struct Point { float x,y,z,r,g,b,a,size; };
    std::array<Point, Capacity> points{};
    std::size_t count = 0;
    GLuint program = 0, vao = 0, vbo = 0;
    GLint viewLocation = -1, projectionLocation = -1, scaleLocation = -1;
    static float noise(float value) { return std::sin(value * 12.9898f + 4.1414f) * .5f + .5f; }
    void add(glm::vec3 position, glm::vec3 color, float alpha, float size) {
        if (count == Capacity || alpha <= 0 || size <= 0) return;
        points[count++] = {position.x,position.y,position.z,color.r,color.g,color.b,alpha,size};
    }
    void buildPresentation(const Game3D& game, glm::vec3 accent) {
        const float clock = game.uiTime;
        if (game.phase == Phase::Hangar) {
            for (int i=0; i<64; ++i) {
                const float angle = i * 6.2831853f / 64.f + clock * .12f;
                add({-2.7f+1.9f*std::cos(angle),-.05f+.64f*std::sin(angle),-.65f},
                    accent, .36f + .18f*std::sin(angle*3+clock), .075f);
            }
        }
        // Lejos de las tarjetas y de los rodillos, para mantener el texto limpio.
        for (int i=0; i<38; ++i) {
            const float x = (noise(float(i)*1.3f)-.5f)*12.f;
            const float y = -3.45f + std::fmod(noise(float(i)*3.7f)*6.9f+clock*.025f,6.9f);
            add({x,y,-2.f}, glm::mix(glm::vec3(.38f,.55f,.9f),accent,noise(float(i))),
                .13f+.11f*std::sin(clock*.8f+float(i)), .018f);
        }
    }
    void buildBossWave(const Game3D& game) {
        const auto& wave = game.bossWave;
        if (!game.orbitalFight() || wave.phase == BossWavePhase::Rest) return;
        const auto& boss = game.enemies.front();
        const glm::vec3 center(boss.pos.x, boss.pos.y, boss.z);
        const bool belt = wave.pattern == BossWavePattern::EquatorialBelt;
        const bool charging = wave.phase == BossWavePhase::Warning;
        const glm::vec3 color = belt ? glm::vec3(1.f,.43f,.13f) : glm::vec3(.66f,.37f,1.f);
        const glm::vec3 bright = belt ? glm::vec3(1.f,.74f,.35f) : glm::vec3(.86f,.73f,1.f);
        const float charge = std::clamp(wave.age / BossWave::WarningTime, 0.f, 1.f);
        // Antes del disparo las líneas convergen en el radio de salida.
        // Después el borde brillante sigue el frente físico de la onda.
        const float radius = charging ? BossWave::StartRadius + 1.4f * (1.f - charge) : wave.radius;
        const float edge = wave.edgeLatitude();
        const float strength = charging ? .38f + .62f * charge : 1.f;
        auto parallel = [&](float r, float latitude, int dots, glm::vec3 tint,
                            float opacity, float size, float azimuthOffset) {
            const float height = r * std::sin(latitude), width = r * std::cos(latitude);
            for (int i=0; i<dots; ++i) {
                const float angle = i * 6.2831853f / dots + azimuthOffset;
                const float pulse = .78f + .22f * std::cos(8.f * angle - 2.3f * wave.age);
                add(center + glm::vec3(width * std::cos(angle), width * std::sin(angle), height),
                    tint, opacity * pulse * strength, size * r);
            }
        };
        const float wake = std::max(BossWave::StartRadius, radius - (BossWave::HalfWidth + .09f * radius));
        for (float side : {-1.f,1.f}) {
            // Los puntos se solapan para dibujar un filamento continuo.
            // La estela queda detrás del frente y se atenúa durante el aviso.
            parallel(radius, side * edge, 112, bright, .82f, .23f, 0.f);
            if (!charging && wake < radius)
                parallel(wake, side * edge, 64, color, .28f, .22f, .04f);
            if (belt) {
                parallel(radius, side * edge * .55f, 36, color, .46f, .092f, .09f);
            } else {
                parallel(radius, side * (edge + .24f), 36, color, .52f, .14f, .045f);
                parallel(radius, side * (edge + .49f), 28, color, .46f, .14f, 0.f);
                parallel(radius, side * 1.31f, 16, color, .43f, .14f, .08f);
            }
        }
        if (belt) parallel(radius, 0.f, 56, color, .55f, .16f, 0.f);
    }

    void buildWorld(const Game3D& game, glm::vec3 accent, glm::vec3 engineColor) {
        const float clock = game.time;
        buildBossWave(game);
        if (const auto* gate = game.nextMeteorOpening()) {
            // Cuatro marcas en el plano de la abertura. Escalan con la perspectiva
            // y las tapan las rocas que haya por delante, igual que el resto del mundo.
            for (int quarter=0; quarter<4; ++quarter) {
                for (int dot=-2; dot<=2; ++dot) {
                    const float angle = quarter*1.5707963f + dot*.10f;
                    const float r = gate->openingRadius*.84f;
                    add({gate->openingCenter.x+r*std::cos(angle),gate->pos.y-.15f,
                         gate->openingCenter.y+r*std::sin(angle)}, {.18f,.86f,1.f}, .95f, .29f);
                }
            }
        }
        for (const auto& spark : game.sparks) {
            const float age = std::clamp(spark.age/std::max(.01f,spark.duration),0.f,1.f);
            const glm::vec3 origin(spark.pos.x,spark.pos.y,spark.z);
            for (int i=0; i<34; ++i) {
                const float azimuth = float(i)*2.399963f;
                const float height = noise(float(i)*7.1f)*2.f-1.f;
                const float radial = std::sqrt(std::max(0.f,1.f-height*height));
                const glm::vec3 direction(std::cos(azimuth)*radial,std::sin(azimuth)*radial,height);
                const glm::vec3 hot = spark.player ? glm::vec3(1.f,.16f,.04f) : glm::vec3(1.f,.57f,.08f);
                const glm::vec3 color = glm::mix(glm::vec3(1.f,.94f,.67f),hot,age);
                add(origin + direction*age*spark.size*(2.f+noise(float(i))*2.f),color,
                    (1.f-age)*(1.f-age), (.3f+spark.size*.45f)*(1.f-age*.78f));
            }
            if (age < .68f) for (int i=0; i<24; ++i) {
                const float angle = i*6.2831853f/24.f;
                add(origin+glm::vec3(std::cos(angle),std::sin(angle),0)*age*spark.size*4.2f,
                    spark.player?glm::vec3(1,.23f,.08f):accent,(.68f-age)*.65f,.2f);
            }
        }
        const bool alive = game.rogueMode ? game.health>0 : game.lives>0;
        if (alive && game.respawn<=0) {
            const auto axes = game.shipAxes();
            auto attached = [&](float x, float y, float z) {
                const auto offset = axes.toWorld(x,y,z);
                return glm::vec3(game.player.x+offset.x,game.player.y+offset.y,game.playerZ+offset.z);
            };
            // El destello nace en el casco al absorber parte de un impacto. Se dibuja
            // durante el mismo intervalo que el golpe y no modifica la colisión.
            if (game.stage != Stage::Evasion && game.damageFlash > 0 &&
                game.modulePower(ModuleType::Armour) > 0) {
                const float remaining = std::clamp(game.damageFlash / .35f, 0.f, 1.f);
                const float radius = .85f + (1.f - remaining) * .55f;
                for (int i = 0; i < 48; ++i) {
                    const float angle = i * 6.2831853f / 48.f;
                    add(attached(radius * std::cos(angle), 0, radius * .69f * std::sin(angle)),
                        {.50f,.74f,1.f}, remaining * .95f, .23f);
                }
            }
            const float separation = game.selectedShip==2?.42f:game.selectedShip==1?.26f:.28f;
            for (float side : {-1.f,1.f}) for (int i=0;i<24;++i) {
                const float age = float(i)/24.f;
                const float jitter = std::sin(clock*40.f+i*2.4f)*.025f*age;
                add(attached(side*separation+jitter,-.58f-age*2.4f,-.02f+std::cos(clock*35+i)*.028f*age),
                    glm::mix(glm::vec3(.86f,.98f,1.f),engineColor,std::min(1.f,age*2.1f)),
                    (1.f-age)*.76f,.19f*(1.f-age*.75f));
            }
            if (game.rogueMode && game.health<game.maxHealth && game.regenDelay<=0 && game.phase==Phase::Playing) {
                for (int i=0;i<30;++i) {
                    const float angle = clock*2.8f+i*.42f;
                    const float h = std::fmod(clock*.7f+i*.073f,1.5f);
                    add({game.player.x+std::cos(angle)*.65f,game.player.y+std::sin(angle)*.38f,
                         game.playerZ-.1f+h}, { .2f,1.f,.55f }, (1.5f-h)*.45f,.15f);
                }
            }
        }
        for (const auto& shot:game.bullets) if (shot.alive) {
            const glm::vec3 color = !shot.ally?glm::vec3(1.f,.24f,.07f):shot.kind==3?
                glm::vec3(.65f,1.f,.25f):glm::vec3(.08f,.76f,1.f);
            const glm::vec3 origin(shot.pos.x,shot.pos.y,shot.z);
            add(origin,color,.66f,shot.kind==3?.75f:.38f);
            if (shot.kind==3) {
                const glm::vec3 direction=glm::normalize(glm::vec3(shot.velocityX,shot.forwardSpeed(),shot.velocityZ));
                for (int i=1;i<6;++i) add(origin-direction*float(i)*.21f,color,.52f*(1.f-float(i)/6.f),.3f);
            }
        }
        for (int i=0;i<96;++i) {
            const float index=float(i);
            const float x=(noise(index*1.7f)-.5f)*70.f;
            const float y=std::fmod(noise(index*3.1f)*120.f-clock*9.f+12000.f,120.f)-8.f;
            const float z=(noise(index*5.9f)-.5f)*34.f;
            add({x,y,z},glm::mix(glm::vec3(.45f,.66f,1.f),accent,noise(index*.9f)),.34f,.11f);
        }
    }
};
}
