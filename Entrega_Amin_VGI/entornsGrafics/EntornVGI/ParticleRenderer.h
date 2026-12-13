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
            glAttachShader(program, vs);
            glAttachShader(program, fs);
            glLinkProgram(program);
            glDeleteShader(vs);
            vs = 0;
            glDeleteShader(fs);
            fs = 0;
            GLint linked = 0;
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (!linked) {
                throw std::runtime_error("No se ha podido enlazar el shader de particulas.");
            }
            viewLocation = glGetUniformLocation(program, "view");
            projectionLocation = glGetUniformLocation(program, "projection");
            scaleLocation = glGetUniformLocation(program, "pointScale");
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vbo);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(points), nullptr, GL_STREAM_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), nullptr);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)(7 * sizeof(float)));
            glBindVertexArray(0);
        } catch (...) {
            if (vs) {
                glDeleteShader(vs);
            }
            if (fs) {
                glDeleteShader(fs);
            }
            release();
            throw;
        }
    }

    void release() {
        if (vbo) {
            glDeleteBuffers(1, &vbo);
        }
        if (vao) {
            glDeleteVertexArrays(1, &vao);
        }
        if (program) {
            glDeleteProgram(program);
        }
        program = vao = vbo = 0;
        count = 0;
    }
    std::size_t lastCount() const { return count; }
    bool valid() const { return program && vao && vbo && glIsBuffer(vbo) && glIsVertexArray(vao); }

    void draw(const Game3D& game,
              const glm::mat4& view,
              const glm::mat4& projection,
              glm::vec3 accent,
              glm::vec3 engineColor) {
        count = 0;
        const bool presentation = isBaseScreen(game.phase);
        if (presentation) {
            buildPresentation(game, accent);
        } else {
            buildWorld(game, accent, engineColor);
        }
        if (!count || !program) {
            return;
        }
        GLint viewport[4]{};
        glGetIntegerv(GL_VIEWPORT, viewport);
        glUseProgram(program);
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(scaleLocation, float(viewport[3]) * 0.5f);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(Point), points.data());
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDrawArrays(GL_POINTS, 0, GLsizei(count));
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glBindVertexArray(0);
        glUseProgram(0);
    }

  private:
    struct Point {
        float x, y, z, r, g, b, a, size;
    };
    std::array<Point, Capacity> points{};
    std::size_t count = 0;
    GLuint program = 0, vao = 0, vbo = 0;
    GLint viewLocation = -1, projectionLocation = -1, scaleLocation = -1;
    static float noise(float value) { return std::sin(value * 12.9898f + 4.1414f) * 0.5f + 0.5f; }
    void add(glm::vec3 position, glm::vec3 color, float alpha, float size) {
        if (count == Capacity || alpha <= 0 || size <= 0) {
            return;
        }
        points[count++] = {position.x, position.y, position.z, color.r, color.g, color.b, alpha, size};
    }
    void buildPresentation(const Game3D& game, glm::vec3 accent) {
        const float clock = game.uiTime;
        if (game.phase == Phase::Hangar) {
            for (int i = 0; i < 64; ++i) {
                const float angle = i * 6.2831853f / 64.0f + clock * 0.12f;
                add({-2.7f + 1.9f * std::cos(angle), -0.05f + 0.64f * std::sin(angle), -0.65f}, accent,
                    0.36f + 0.18f * std::sin(angle * 3 + clock), 0.075f);
            }
        }
        // Lejos de las tarjetas y de los rodillos, para mantener el texto limpio.
        for (int i = 0; i < 38; ++i) {
            const float x = (noise(float(i) * 1.3f) - 0.5f) * 12.0f;
            const float y = -3.45f + std::fmod(noise(float(i) * 3.7f) * 6.9f + clock * 0.025f, 6.9f);
            add({x, y, -2.0f}, glm::mix(glm::vec3(0.38f, 0.55f, 0.9f), accent, noise(float(i))),
                0.13f + 0.11f * std::sin(clock * 0.8f + float(i)), 0.018f);
        }
    }
    void buildWorld(const Game3D& game, glm::vec3 accent, glm::vec3 engineColor) {
        const float clock = game.time;
        if (const auto* gate = game.nextMeteorOpening()) {
            // Cuatro marcas en el plano de la abertura. Escalan con la perspectiva
            // y las tapan las rocas que haya por delante, igual que el resto del mundo.
            for (int quarter = 0; quarter < 4; ++quarter) {
                for (int dot = -2; dot <= 2; ++dot) {
                    const float angle = quarter * 1.5707963f + dot * 0.10f;
                    const float r = gate->openingRadius * 0.84f;
                    add({gate->openingCenter.x + r * std::cos(angle), gate->pos.y - 0.15f,
                         gate->openingCenter.y + r * std::sin(angle)},
                        {0.18f, 0.86f, 1.0f}, 0.95f, 0.29f);
                }
            }
        }
        for (const auto& spark : game.sparks) {
            const float age = std::clamp(spark.age / std::max(0.01f, spark.duration), 0.0f, 1.0f);
            const glm::vec3 origin(spark.pos.x, spark.pos.y, spark.z);
            for (int i = 0; i < 34; ++i) {
                const float azimuth = float(i) * 2.399963f;
                const float height = noise(float(i) * 7.1f) * 2.0f - 1.0f;
                const float radial = std::sqrt(std::max(0.0f, 1.0f - height * height));
                const glm::vec3 direction(std::cos(azimuth) * radial, std::sin(azimuth) * radial, height);
                const glm::vec3 hot =
                    spark.player ? glm::vec3(1.0f, 0.16f, 0.04f) : glm::vec3(1.0f, 0.57f, 0.08f);
                const glm::vec3 color = glm::mix(glm::vec3(1.0f, 0.94f, 0.67f), hot, age);
                add(origin + direction * age * spark.size * (2.0f + noise(float(i)) * 2.0f), color,
                    (1.0f - age) * (1.0f - age), (0.3f + spark.size * 0.45f) * (1.0f - age * 0.78f));
            }
            if (age < 0.68f) {
                for (int i = 0; i < 24; ++i) {
                    const float angle = i * 6.2831853f / 24.0f;
                    add(origin + glm::vec3(std::cos(angle), std::sin(angle), 0) * age * spark.size * 4.2f,
                        spark.player ? glm::vec3(1, 0.23f, 0.08f) : accent, (0.68f - age) * 0.65f, 0.2f);
                }
            }
        }
        const bool alive = game.rogueMode ? game.health > 0 : game.lives > 0;
        if (alive && game.respawn <= 0) {
            const auto axes = game.shipAxes();
            auto attached = [&](float x, float y, float z) {
                const auto offset = axes.toWorld(x, y, z);
                return glm::vec3(game.player.x + offset.x, game.player.y + offset.y, game.playerZ + offset.z);
            };
            // El destello nace en el casco al absorber parte de un impacto. Se dibuja
            // durante el mismo intervalo que el golpe y no modifica la colisión.
            if (game.stage != Stage::Evasion && game.damageFlash > 0 &&
                game.modulePower(ModuleType::Armour) > 0) {
                const float remaining = std::clamp(game.damageFlash / 0.35f, 0.0f, 1.0f);
                const float radius = 0.85f + (1.0f - remaining) * 0.55f;
                for (int i = 0; i < 48; ++i) {
                    const float angle = i * 6.2831853f / 48.0f;
                    add(attached(radius * std::cos(angle), 0, radius * 0.69f * std::sin(angle)),
                        {0.50f, 0.74f, 1.0f}, remaining * 0.95f, 0.23f);
                }
            }
            if (!game.cockpitView() && std::abs(game.lateralThrust) > 0.01f) {
                const float side = game.lateralThrust > 0.0f ? -1.0f : 1.0f;
                const float power = std::abs(game.lateralThrust);
                constexpr float ports[][2] = {{0.544f, 0.406f}, {0.474f, 0.393f}, {0.57f, 0.57f}};
                // Dos toberas laterales expulsan el chorro en sentido opuesto al empuje.
                for (int port = 0; port < 2; ++port) {
                    for (int i = 0; i < 28; ++i) {
                        const float nozzle = port == 0 ? -0.31f : -0.17f;
                        const float wing = ports[std::clamp(game.selectedShip, 0, 2)][port];
                        const float u = float(i) / 27.0f;
                        const float flicker = std::sin(clock * 43.0f + i * 0.67f + nozzle);
                        add(attached(side * (wing + u * (0.24f + 0.95f * power)),
                                     nozzle + 0.046f * u * flicker, 0.025f),
                            glm::mix(glm::vec3(0.93f, 0.98f, 1.0f), glm::vec3(0.23f, 0.65f, 0.98f), u),
                            power * (1.0f - u) * 0.94f, 0.42f + 0.08f * u);
                    }
                }
            }
            float separation = 0.28f;
            if (game.selectedShip == 1) {
                separation = 0.26f;
            }
            if (game.selectedShip == 2) {
                separation = 0.42f;
            }
            for (float side : {-1.0f, 1.0f}) {
                for (int i = 0; i < 24; ++i) {
                    const float age = float(i) / 24.0f;
                    const float jitter = std::sin(clock * 40.0f + i * 2.4f) * 0.025f * age;
                    add(attached(side * separation + jitter, -0.58f - age * 2.4f,
                                 -0.02f + std::cos(clock * 35 + i) * 0.028f * age),
                        glm::mix(glm::vec3(0.86f, 0.98f, 1.0f), engineColor, std::min(1.0f, age * 2.1f)),
                        (1.0f - age) * 0.76f, 0.19f * (1.0f - age * 0.75f));
                }
            }
            if (game.rogueMode && game.health < game.maxHealth && game.regenDelay <= 0 &&
                game.phase == Phase::Playing) {
                for (int i = 0; i < 30; ++i) {
                    const float angle = clock * 2.8f + i * 0.42f;
                    const float h = std::fmod(clock * 0.7f + i * 0.073f, 1.5f);
                    add({game.player.x + std::cos(angle) * 0.65f, game.player.y + std::sin(angle) * 0.38f,
                         game.playerZ - 0.1f + h},
                        {0.2f, 1.0f, 0.55f}, (1.5f - h) * 0.45f, 0.15f);
                }
            }
        }
        for (const auto& shot : game.bullets) {
            if (shot.alive) {
                glm::vec3 color(0.08f, 0.76f, 1.0f);
                if (!shot.ally) {
                    color = {1.0f, 0.24f, 0.07f};
                } else if (shot.kind == 3) {
                    color = {0.65f, 1.0f, 0.25f};
                }
                const glm::vec3 origin(shot.pos.x, shot.pos.y, shot.z);
                add(origin, color, 0.66f, shot.kind == 3 ? 0.75f : 0.38f);
                if (shot.kind == 3) {
                    const glm::vec3 direction =
                        glm::normalize(glm::vec3(shot.velocityX, shot.forwardSpeed(), shot.velocityZ));
                    for (int i = 1; i < 6; ++i) {
                        add(origin - direction * float(i) * 0.21f, color, 0.52f * (1.0f - float(i) / 6.0f),
                            0.3f);
                    }
                }
            }
        }
        // Polvo próximo en coordenadas del mundo. Repetir el volumen alrededor
        // del piloto deja ver el desplazamiento lateral también al volar de espaldas.
        const glm::vec3 pilot(game.player.x, game.player.y, game.playerZ);
        for (int i = 0; i < 160; ++i) {
            const float k = float(i);
            glm::vec3 dust = 36.0f * glm::vec3(noise(k * 1.39f), noise(k * 2.83f), noise(k * 4.77f));
            if (game.stage == Stage::Evasion) {
                dust.y -= 11.0f * clock;
            }
            const glm::vec3 offset = glm::mod(dust - pilot + 18.0f, 36.0f) - 18.0f;
            const float distance = glm::length(offset);
            const float alpha =
                glm::smoothstep(2.0f, 5.0f, distance) * (1.0f - glm::smoothstep(13.0f, 18.0f, distance));
            add(pilot + offset, {0.69f, 0.84f, 1.0f}, 0.52f * alpha, 0.075f + 0.04f * noise(k));
        }
        for (int i = 0; i < 96; ++i) {
            const float index = float(i);
            const float x = (noise(index * 1.7f) - 0.5f) * 70.0f;
            const float y = std::fmod(noise(index * 3.1f) * 120.0f - clock * 9.0f + 12000.0f, 120.0f) - 8.0f;
            const float z = (noise(index * 5.9f) - 0.5f) * 34.0f;
            add({x, y, z}, glm::mix(glm::vec3(0.45f, 0.66f, 1.0f), accent, noise(index * 0.9f)), 0.34f,
                0.11f);
        }
    }
};
}
