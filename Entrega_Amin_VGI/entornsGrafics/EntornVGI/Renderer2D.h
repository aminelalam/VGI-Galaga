#pragma once
#include "Game3D.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>
namespace galaga {
namespace camera3d {
struct Frame;
}
// Screen-space HUD; all ships and projectiles are solid meshes in Renderer3D.
class Renderer2D {
  public:
    void initialize();
    void release();
    void background(const Game3D&, int width, int height, const camera3d::Frame* orbitCamera = nullptr);
    void
    overlay(const Game3D&, int width, int height, Vec2 sight, const Enemy* aligned, const camera3d::Frame&);
    bool hasVertexArray() const;
    unsigned int drawCount() const { return frameBatches; }
    static std::filesystem::path executableDirectory();

  private:
    struct Vertex {
        float x, y, u, v, r, g, b, a;
    };
    struct Color {
        float r, g, b, a = 1;
    };
    struct Batch {
        unsigned int texture;
        int first, count;
    };
    unsigned int program = 0, vao = 0, vbo = 0, white = 0, font = 0;
    unsigned int nebula = 0;
    int environmentLocation = -1, rayBasisLocation = -1;
    unsigned int titleTexture = 0;
    float nebulaAspect = 1.0f;
    float titleAspect = 1.0f;
    std::array<int, 256> advance{};
    int cellSize = 0, baseline = 0, leftMargin = 0, capHeight = 0;
    std::vector<Vertex> vertices;
    std::vector<Batch> batches;
    int pendingStart = 0;
    unsigned int frameBatches = 0;
    void begin(int width, int height);
    void finish();
    void flush(unsigned int texture = 0);
    void
    quad(float x, float y, float w, float h, Color, float u1 = 0, float v1 = 0, float u2 = 1, float v2 = 1);
    void border(float x, float y, float w, float h, Color);
    void text(const std::string&, float x, float y, int height, Color, bool center = false);
    float textWidth(const std::string& cells, int height) const;
    void drawGlyphs(const std::string& cells, float x, float y, int height, Color);
    void wrappedText(const std::string&, float x, float y, float width, int height, Color, int maxLines = 4);
    void gradient(float x, float y, float w, float h, Color from, Color to, bool horizontal = false);
    void line(float x1, float y1, float x2, float y2, float thickness, Color);
    void glow(float x, float y, float radius, Color);
    void circle(float x, float y, float radius, Color, float thickness = 1);
    void panel(float x, float y, float w, float h, Color accent, bool selected = false);
    void bossWaveBar(const Game3D&);
    void cockpitRadar(const Game3D&, const Enemy* aligned);
    void edgeWarnings(const Game3D&, const camera3d::Frame&);
    void moduleIcon(ModuleType type, float x, float y, Color color);
    void equipmentSlots(const Game3D&, float y, bool expanded);
    static Color skinColor(int);
    static Color moduleColor(ModuleType);
};
}
