#pragma once
#include "GameCamera3D.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace galaga {
struct EdgeContact {
    glm::vec2 point{}, direction{};
    bool behind = false, attacking = false;
    int priority = 0;
    float distance = 0.0f;
};

inline std::array<EdgeContact, 3> offscreenContacts(const Game3D& game, const camera3d::Frame& frame) {
    std::array<EdgeContact, 3> result{};
    if (game.phase != Phase::Playing || game.stage == Stage::Evasion) {
        return result;
    }
    std::array<EdgeContact, 8> sectors{};
    const glm::mat4 vp = frame.projection * frame.view;
    const glm::vec3 pilot(game.player.x, game.player.y, game.playerZ);
    auto moreUrgent = [](const EdgeContact& a, const EdgeContact& b) {
        return a.priority != b.priority ? a.priority > b.priority : a.distance < b.distance;
    };
    for (const Enemy& e : game.enemies) {
        if (!e.alive || e.timer < 0.0f || e.phase == EnemyPhase::Entering) {
            continue;
        }
        const glm::vec3 position(e.pos.x, e.pos.y, e.z);
        const glm::vec4 clip = vp * glm::vec4(position, 1);
        // El HUD ocupa los extremos superior e inferior del rectángulo de juego.
        if (clip.w > 0.0f && std::abs(clip.x) <= clip.w && std::abs(clip.y) <= 0.855f * clip.w) {
            continue;
        }
        glm::vec2 delta(640.0f * clip.x, -360.0f * clip.y);
        // No dividir por w negativo: invertiría el lado de una nave a popa.
        if (glm::length(delta) < 0.001f) {
            delta = {0, 1};
        }
        const glm::vec2 dir = glm::normalize(delta);
        const float reach = 1.0f / std::max(std::abs(dir.x) / 614.0f, std::abs(dir.y) / 278.0f);
        const int priority = e.phase == EnemyPhase::Diving      ? 4
                             : e.phase == EnemyPhase::Warning   ? 3
                             : e.phase == EnemyPhase::Returning ? 2
                                                                : 1;
        const EdgeContact next{
            glm::vec2(640, 360) + reach * dir, dir, clip.w <= 0.0f, priority >= 3, priority,
            glm::distance(pilot, position)};
        const int sector = (int(std::floor(std::atan2(dir.y, dir.x) * 4.0f / 3.14159265f + 0.5f)) + 8) % 8;
        if (moreUrgent(next, sectors[sector])) {
            sectors[sector] = next;
        }
    }
    std::sort(sectors.begin(), sectors.end(), moreUrgent);
    int count = 0;
    for (const auto& c : sectors) {
        if (!c.priority || count == int(result.size())) {
            break;
        }
        bool overlaps = false;
        for (int i = 0; i < count; ++i) {
            overlaps |= glm::distance(c.point, result[i].point) < 70.0f;
        }
        if (!overlaps) {
            result[count++] = c;
        }
    }
    return result;
}
}
