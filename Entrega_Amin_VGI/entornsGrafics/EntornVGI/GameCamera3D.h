#pragma once
#include "Game3D.h"
#include <glm/gtc/matrix_transform.hpp>

namespace galaga::camera3d {
struct Frame {
    glm::mat4 view{1}, projection{1}, shipOrientation{1};
    glm::vec3 eye{};
};

inline Frame base(bool menu, float playerX, float playerZ, bool cockpit) {
    Frame frame;
    if (menu) {
        frame.eye = {0, 0, 12};
        frame.view = glm::lookAt(frame.eye, glm::vec3(0), glm::vec3(0, 1, 0));
        frame.projection = glm::ortho(-6.4f, 6.4f, -3.6f, 3.6f, 0.1f, 40.0f);
    } else if (cockpit) {
        frame.eye = {playerX, -3.9f, playerZ + 0.25f};
        frame.view = glm::lookAt(frame.eye, frame.eye + glm::vec3(0, 1, 0), glm::vec3(0, 0, 1));
        frame.projection = glm::perspective(glm::radians(64.0f), 1280.0f / 720.0f, 0.08f, 250.0f);
    } else {
        // Chase camera in a flight-relative world: +Y forward, +Z altitude.
        // Follow altitude fully so the ship stays visible at both control limits.
        const float follow = playerX * 0.75f;
        frame.eye = {follow, -12.5f, playerZ + 2.3f};
        frame.view = glm::lookAt(frame.eye, glm::vec3(follow, 18, playerZ + 0.6f), glm::vec3(0, 0, 1));
        frame.projection = glm::perspective(glm::radians(55.0f), 1280.0f / 720.0f, 0.1f, 250.0f);
    }
    return frame;
}

inline Frame scene(const Game3D& g) {
    const bool presentation = isBaseScreen(g.phase), cockpit = g.cockpitView();
    auto frame = base(presentation, g.player.x, g.playerZ, cockpit);
    if (!presentation && g.usesOrbit()) {
        const auto axes = g.orbit.axes();
        const glm::vec3 right(axes.right.x, axes.right.y, axes.right.z);
        const glm::vec3 forward(axes.forward.x, axes.forward.y, axes.forward.z);
        const glm::vec3 up(axes.up.x, axes.up.y, axes.up.z);
        frame.shipOrientation =
            glm::mat4(glm::vec4(right, 0), glm::vec4(forward, 0), glm::vec4(up, 0), glm::vec4(0, 0, 0, 1));
        const glm::vec3 pilot(g.player.x, g.player.y, g.playerZ);
        if (cockpit) {
            frame.eye = pilot + 0.10f * forward + 0.25f * up;
            frame.view = glm::lookAt(frame.eye, frame.eye + forward, up);
        } else if (g.formationOrbit()) {
            const auto center = Game3D::FormationCenter;
            // Seguir parte del desplazamiento mantiene la nave a la vista sin
            // arrastrar el bloque hasta el borde al apuntar a una esquina.
            const auto follow = 0.55f * g.formationOffset.x * right + 0.75f * g.formationOffset.y * up;
            frame.eye = pilot - 11.0f * forward + 2.2f * up;
            frame.view = glm::lookAt(frame.eye, glm::vec3(center.x, center.y, center.z) + follow, up);
        } else {
            const auto& boss = g.enemies.front();
            frame.eye = pilot - 7.0f * forward + 2.3f * up;
            frame.view = glm::lookAt(frame.eye, glm::vec3(boss.pos.x, boss.pos.y, boss.z), up);
        }
    }
    if (g.rogueMode && !presentation && !cockpit && g.damageFlash > 0) {
        const float intensity = std::min(1.0f, g.damageFlash / 0.35f);
        frame.view =
            glm::translate(glm::mat4(1), glm::vec3(std::sin(g.time * 105.0f) * 0.055f * intensity,
                                                   std::cos(g.time * 87.0f) * 0.035f * intensity, 0)) *
            frame.view;
    }
    return frame;
}

inline AimRay pointerRay(const Game3D& game, Vec2 hudPoint) {
    const Frame frame = scene(game);
    const auto inverse = glm::inverse(frame.projection * frame.view);
    const glm::vec2 ndc(hudPoint.x / 640.0f - 1.0f, 1.0f - hudPoint.y / 360.0f);
    const glm::vec4 nearClip = inverse * glm::vec4(ndc, -1, 1);
    const glm::vec4 farClip = inverse * glm::vec4(ndc, 1, 1);
    const glm::vec3 origin = glm::vec3(nearClip) / nearClip.w;
    const auto dir = glm::normalize(glm::vec3(farClip) / farClip.w - origin);
    return {{origin.x, origin.y, origin.z}, {dir.x, dir.y, dir.z}, true, hudPoint, true};
}

inline Vec2 projectToHud(const Frame& frame, FlightVector point) {
    const auto clip = frame.projection * frame.view * glm::vec4(point.x, point.y, point.z, 1);
    return {(1.0f + clip.x / clip.w) * 640.0f, (1.0f - clip.y / clip.w) * 360.0f};
}
}
