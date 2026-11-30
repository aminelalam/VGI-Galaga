#pragma once
#include <algorithm>

namespace galaga::ui {
// El HUD se dibuja en un lienzo de 1280 x 720. El ratón usa el mismo
// encuadre, incluidas las bandas negras de una ventana 4:3 o ultrapanorámica.
struct Viewport {
    int left, bottom, width, height;
};

inline Viewport fitViewport(int width, int height) {
    const float scale = std::min(width / 1280.f, height / 720.f);
    const int w = int(1280 * scale), h = int(720 * scale);
    return {(width - w) / 2, (height - h) / 2, w, h};
}

struct Rect {
    float x, y, w, h;
    constexpr bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

constexpr Rect shipCard(int index) { return {215.f + 300 * index, 238, 250, 265}; }
inline constexpr Rect launch{385, 548, 510, 53};
inline constexpr Rect hangar{235, 617, 300, 38};
inline constexpr Rect slots{745, 617, 300, 38};

inline constexpr Rect previousShip{141, 181, 56, 45};
inline constexpr Rect nextShip{543, 181, 56, 45};
constexpr Rect paint(int index) {
    return {740.f + (index % 3) * 145, 228.f + (index / 3) * 83, 132, 69};
}
inline constexpr Rect hangarLaunch{125, 594, 490, 50};
inline constexpr Rect hangarBack{233, 648, 274, 31};
inline constexpr Rect hangarSlots{740, 604, 422, 44};
inline constexpr Rect spin{395, 500, 490, 52};
inline constexpr Rect slotsHangar{290, 638, 335, 40};
inline constexpr Rect slotsBack{655, 638, 335, 40};

constexpr Rect upgradeCard(int index, int count) {
    const float totalWidth = count * 310.f + (count - 1) * 28.f;
    return {(1280.f - totalWidth) * .5f + index * 338.f, 190, 310, 300};
}
inline constexpr Rect continueUpgrade{415, 650, 450, 44};
}
