#pragma once
#include "Mesh3D.h"
#include "Renderer2D.h"
#include "ParticleRenderer.h"
#include <ostream>
namespace galaga {
class Renderer3D {
  public:
    void initialize();
    void release();
    void draw(const Game3D&, int width, int height);
    Vec2 projectToHud(const Game3D&, FlightVector point);
    bool modern() const { return program != 0; }
    bool verifyGpu(std::ostream&) const;
    bool verifyFraming(const Game3D&, std::ostream&);
    bool orbitInFrame(const Game3D&) const;
    bool verifyLighting(std::ostream&);
    unsigned int uploadCount() const { return models.uploadCount(); }
    unsigned int drawCount() const { return draws; }
    unsigned int hudDrawCount() const { return hud.drawCount(); }
    int samplesPerPixel() const { return smoothTarget ? sampleCount : 1; }
    std::size_t particleCount() const { return particles.lastCount(); }
    void toggleWireframe() { wireframeMode = !wireframeMode; }
    // Same geometry and shader, different camera: verifies real solid models.
    void modelGallery(int width, int height, float angle, bool wireframe = false);

  private:
    Renderer2D hud;
    ModelLibrary models;
    ParticleRenderer particles;
    unsigned int program = 0, draws = 0;
    unsigned int waveProgram = 0, waveVao = 0;
    int waveViewProjection = -1, waveCenter = -1, waveEye = -1, waveParams = -1, waveLimits = -1,
        waveGrid = -1;
    void drawWave(const Game3D& game);
    int modelLocation = -1, viewLocation = -1, projectionLocation = -1, normalLocation = -1,
        tintLocation = -1, eyeLocation = -1;
    int emissionLocation = -1, ambientLocation = -1, diffuseLocation = -1, specularLocation = -1,
        shininessLocation = -1;
    int lightPositionLocation = -1, lightDiffuseLocation = -1, lightSpecularLocation = -1,
        ambientLightLocation = -1;
    int pulsePositionLocation = -1, pulseLightLocation = -1;
    int cockpitThrustLocation = -1;
    int wingAngleLocation = -1;
    int skinColorLocation = -1, skinAccentLocation = -1, skinAmountLocation = -1, skinPatternLocation = -1;
    glm::mat4 view{1}, projection{1};
    glm::vec3 eye{0, -4.5f, 22};
    bool wireframeMode = false;
    unsigned int smoothTarget = 0, smoothColor = 0, smoothDepth = 0;
    int targetWidth = 0, targetHeight = 0, sampleCount = 1;
    int beginSmoothFrame(int width, int height);
    void finishSmoothFrame(int destination);
    void releaseSmoothTarget();
    void begin3D();
    void camera(bool menu, float playerX = 0, float playerZ = 0, bool cockpit = false);
    void instance(
        const Mesh3D&, const glm::mat4&, glm::vec4 tint = glm::vec4(1), float emission = 0, int skin = 0);
};
}
