#pragma once
#include <algorithm>

namespace galaga::ui {
// El HUD se dibuja en un lienzo de 1280 x 720. El ratón usa el mismo
// encuadre, incluidas las bandas negras de una ventana 4:3 o ultrapanorámica.
struct Viewport {
    int left, bottom, width, height;
};

inline Viewport fitViewport(int width, int height) {
    const float scale = std::min(width / 1280.0f, height / 720.0f);
    const int w = int(1280 * scale), h = int(720 * scale);
    return {(width - w) / 2, (height - h) / 2, w, h};
}

struct Rect {
    float x, y, w, h;
    constexpr bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

enum HomeItem { Play, Hangar, Audio, Exit, HomeCount };
constexpr Rect homeButton(int index) {
    return {112, 268.0f + 68 * index, 405, 56};
}
inline constexpr Rect selectorBack{48, 76, 150, 44};
constexpr Rect difficultyButton(int index) {
    return {459.0f + 185 * index, 151, 177, 42};
}
enum AudioRow { Music, Effects, Mute, Back, AudioCount };
constexpr Rect audioRow(int index) {
    return {212, 211.0f + 99 * index, 856, 80};
}
constexpr Rect lessVolume(int row) {
    return {557, audioRow(row).y + 19, 44, 42};
}
constexpr Rect volumeTrack(int row) {
    return {621, audioRow(row).y + 18, 233, 44};
}
constexpr Rect moreVolume(int row) {
    return {874, audioRow(row).y + 19, 44, 42};
}
inline constexpr Rect audioBack{212, 566, 272, 49};
inline constexpr Rect resume{348, 350, 282, 48};
inline constexpr Rect pauseSettings{650, 350, 282, 48};
inline constexpr Rect abandon{418, 431, 444, 45};

constexpr Rect shipCard(int index) {
    return {215.0f + 300 * index, 238, 250, 265};
}
inline constexpr Rect launch{385, 548, 510, 53};
inline constexpr Rect hangar{235, 617, 300, 38};
inline constexpr Rect slots{745, 617, 300, 38};

inline constexpr Rect previousShip{141, 181, 56, 45};
inline constexpr Rect nextShip{543, 181, 56, 45};
constexpr Rect paint(int index) {
    return {740.0f + (index % 3) * 145, 228.0f + (index / 3) * 83, 132, 69};
}
inline constexpr Rect hangarLaunch{125, 594, 490, 50};
inline constexpr Rect hangarBack{233, 648, 274, 31};
inline constexpr Rect hangarSlots{740, 604, 422, 44};
inline constexpr Rect spin{395, 500, 490, 52};
inline constexpr Rect slotsHangar{290, 638, 335, 40};
inline constexpr Rect slotsBack{655, 638, 335, 40};

constexpr Rect upgradeCard(int index, int count) {
    const float totalWidth = count * 310.0f + (count - 1) * 28.0f;
    return {(1280.0f - totalWidth) * 0.5f + index * 338.0f, 190, 310, 300};
}
inline constexpr Rect continueUpgrade{415, 650, 450, 44};
}
