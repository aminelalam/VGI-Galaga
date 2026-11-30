#pragma once

namespace galaga {
// Los porcentajes controlan cada canal sobre el balance original de la mezcla.
struct AudioSettings {
    int music = 100;
    int effects = 100;
    bool muted = false;
};
}
