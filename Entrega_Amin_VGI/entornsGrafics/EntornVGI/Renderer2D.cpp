#include "pch.h"
#include "Renderer2D.h"
#include "CombatPace.h"
#include "OffscreenContacts.h"
#include <glm/gtc/type_ptr.hpp>
#include "DemoMenuLayout.h"
#include <gl/SOIL2.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
namespace galaga {
namespace {
// El atlas está ordenado por el código latino de cada letra. Decodificar antes
// de medir evita que una tilde desplace el centro de un botón.
std::string hudGlyphs(const std::string& utf8) {
    std::string cells;
    for (size_t i = 0; i < utf8.size(); ++i) {
        unsigned char c = utf8[i];
        if (c < 128) {
            cells.push_back(c);
        } else if ((c == 0xc2 || c == 0xc3) && i + 1 < utf8.size() &&
                   (static_cast<unsigned char>(utf8[i + 1]) & 0xc0) == 0x80) {
            const unsigned char next = utf8[++i];
            cells.push_back(static_cast<char>(((c & 3) << 6) | (next & 63)));
        } else if ((c & 0xc0) != 0x80) {
            cells.push_back('?');
        }
    }
    return cells;
}

// Abrimos el PNG por su ruta Unicode y dejamos a SOIL decodificar los bytes.
GLuint pngTexture(const std::filesystem::path& path, int& width, int& height, bool mipmaps) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = file.tellg();
    if (length <= 0 || length > 32 * 1024 * 1024) {
        return 0;
    }
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), length)) {
        return 0;
    }
    int channels = 0;
    auto* pixels =
        SOIL_load_image_from_memory(bytes.data(), int(length), &width, &height, &channels, SOIL_LOAD_RGBA);
    if (!pixels) {
        return 0;
    }
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    GLuint texture = 0;
    if (width > 0 && height > 0 && width <= maxSize && height <= maxSize) {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        GLint uploaded = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &uploaded);
        if (uploaded != width) {
            glDeleteTextures(1, &texture);
            texture = 0;
        } else if (mipmaps) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
            glGenerateMipmap(GL_TEXTURE_2D);
        }
    }
    SOIL_free_image_data(pixels);
    return texture;
}

// El HUD cuenta las alturas en píxeles de mayúscula. Una anchura algo menor
// conserva el espacio para los contadores sin comprimir el texto de cada botón.
constexpr float GlyphWidthScale = 0.89f;
}
std::filesystem::path Renderer2D::executableDirectory() {
    wchar_t path[32768]{};
    GetModuleFileNameW(nullptr, path, 32768);
    return std::filesystem::path(path).parent_path();
}
void Renderer2D::initialize() {
    const char* vs = R"(#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 color;
out vec2 texCoord;out vec4 tint;out vec3 skyRay;
uniform mat3 rayBasis;
void main(){
    gl_Position=vec4(position.x/640.0-1.0,1.0-position.y/360.0,0,1);
    texCoord=uv; tint=color;
    skyRay=rayBasis*vec3(gl_Position.xy,-1);
})";
    const char* fs = R"(#version 330 core
in vec2 texCoord;in vec4 tint;in vec3 skyRay;
out vec4 outColor;uniform sampler2D image;uniform bool environment;
vec2 skyUV(vec2 center,vec2 axes){
    return center+.45*tanh(vec2(1.4,2.0)*axes);
}
void main(){
    if (!environment) { outColor=texture(image,texCoord)*tint; return; }
    vec3 d=normalize(skyRay);
    vec3 weights=pow(abs(d),vec3(8));
    weights/=weights.x+weights.y+weights.z;
    // Tres proyecciones ortogonales se solapan en las diagonales de la esfera.
    vec2 uvX=skyUV(vec2(.50,.46),vec2(-sign(d.x)*d.y,-d.z));
    vec2 uvY=skyUV(vec2(.50,.52),vec2(sign(d.y)*d.x,-d.z));
    vec2 uvZ=skyUV(vec2(.46,.50),vec2(d.x,sign(d.z)*d.y));
    outColor=tint*(weights.x*texture(image,uvX)+weights.y*texture(image,uvY)+weights.z*texture(image,uvZ));
})";
    auto compile = [](GLenum type, const char* source) {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &source, nullptr);
        glCompileShader(sh);
        GLint ok = 0;
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048]{};
            glGetShaderInfoLog(sh, 2048, nullptr, log);
            glDeleteShader(sh);
            throw std::runtime_error(log);
        }
        return sh;
    };
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    program = glCreateProgram();
    glAttachShader(program, v);
    glAttachShader(program, f);
    glLinkProgram(program);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        throw std::runtime_error("No se ha podido enlazar el shader HUD.");
    }
    environmentLocation = glGetUniformLocation(program, "environment");
    rayBasisLocation = glGetUniformLocation(program, "rayBasis");
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));
    auto texture = [](GLuint& id, int w, int h, const unsigned char* data) {
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    unsigned char pixel[] = {255, 255, 255, 255};
    texture(white, 1, 1, pixel);
    const auto assets = executableDirectory() / L"Recursos_Galaga3D";
    std::ifstream metrics(assets / L"fonts" / L"interfaz.txt");
    if (!(metrics >> cellSize >> baseline >> leftMargin >> capHeight) || cellSize <= 0 || capHeight <= 0 ||
        baseline > cellSize || leftMargin < 0) {
        throw std::runtime_error("No se pueden leer las medidas de la fuente del HUD.");
    }
    for (int& size : advance) {
        if (!(metrics >> size) || size < 0 || size > cellSize) {
            throw std::runtime_error("Medidas de la fuente del HUD incorrectas.");
        }
    }
    int width = 0, height = 0;
    font = pngTexture(assets / L"fonts" / L"interfaz.png", width, height, true);
    if (!font || width != cellSize * 16 || height != width) {
        throw std::runtime_error("Falta el atlas de la interfaz o su formato es incorrecto.");
    }
    titleTexture = pngTexture(assets / L"fonts" / L"titulo.png", width, height, true);
    if (titleTexture) {
        titleAspect = float(width) / height;
    }
    nebula = pngTexture(assets / L"hud" / L"nebulosa.png", width, height, true);
    if (nebula) {
        nebulaAspect = float(width) / height;
    }
    glBindVertexArray(0);
}
void Renderer2D::release() {
    if (nebula) {
        glDeleteTextures(1, &nebula);
    }
    if (titleTexture) {
        glDeleteTextures(1, &titleTexture);
    }
    if (font) {
        glDeleteTextures(1, &font);
    }
    if (white) {
        glDeleteTextures(1, &white);
    }
    if (vbo) {
        glDeleteBuffers(1, &vbo);
    }
    if (vao) {
        glDeleteVertexArrays(1, &vao);
    }
    if (program) {
        glDeleteProgram(program);
    }
    nebula = titleTexture = font = white = vbo = vao = program = 0;
}
void Renderer2D::begin(int width, int height) {
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    const auto view = ui::fitViewport(width, height);
    glViewport(view.left, view.bottom, view.width, view.height);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "image"), 0);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(environmentLocation, GL_FALSE);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
}
bool Renderer2D::hasVertexArray() const {
    return vao && glIsVertexArray(vao) && glIsBuffer(vbo);
}
void Renderer2D::finish() {
    flush();
    // One upload for the complete HUD pass; retain draw ordering for overlays.
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
    for (const auto& batch : batches) {
        glBindTexture(GL_TEXTURE_2D, batch.texture);
        glDrawArrays(GL_TRIANGLES, batch.first, batch.count);
    }
    frameBatches += static_cast<unsigned int>(batches.size());
    vertices.clear();
    batches.clear();
    pendingStart = 0;
    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_BLEND);
}
void Renderer2D::flush(unsigned int texture) {
    const int count = static_cast<int>(vertices.size()) - pendingStart;
    if (count == 0) {
        return;
    }
    const auto atlas = texture ? texture : white;
    // Dos líneas seguidas del mismo atlas pueden salir en una llamada.
    // Conservamos el orden para que la transparencia siga componiéndose igual.
    if (!batches.empty() && batches.back().texture == atlas) {
        batches.back().count += count;
    } else {
        batches.push_back({atlas, pendingStart, count});
    }
    pendingStart += count;
}
void Renderer2D::quad(float x, float y, float w, float h, Color c, float u1, float v1, float u2, float v2) {
    Vertex a{x, y, u1, v1, c.r, c.g, c.b, c.a}, b{x + w, y, u2, v1, c.r, c.g, c.b, c.a},
        d{x, y + h, u1, v2, c.r, c.g, c.b, c.a}, e{x + w, y + h, u2, v2, c.r, c.g, c.b, c.a};
    vertices.insert(vertices.end(), {a, b, e, a, e, d});
}
void Renderer2D::border(float x, float y, float w, float h, Color c) {
    quad(x, y, w, 2, c);
    quad(x, y + h - 2, w, 2, c);
    quad(x, y, 2, h, c);
    quad(x + w - 2, y, 2, h, c);
}
float Renderer2D::textWidth(const std::string& cells, int height) const {
    int width = 0;
    for (unsigned char c : cells) {
        width += advance[c];
    }
    return width * (height * GlyphWidthScale / capHeight);
}

void Renderer2D::drawGlyphs(const std::string& cells, float x, float y, int height, Color color) {
    const float sy = float(height) / capHeight, sx = sy * GlyphWidthScale;
    const float top = y - (baseline - capHeight) * sy;
    flush();
    for (unsigned char c : cells) {
        if (c != ' ') {
            const float u = (c % 16) / 16.0f, v = (c / 16) / 16.0f;
            quad(x - leftMargin * sx, top, cellSize * sx, cellSize * sy, color, u, v, u + 1.0f / 16,
                 v + 1.0f / 16);
        }
        x += advance[c] * sx;
    }
    flush(font);
}

void Renderer2D::text(const std::string& value, float x, float y, int height, Color color, bool center) {
    const auto cells = hudGlyphs(value);
    if (center) {
        x -= textWidth(cells, height) / 2;
    }
    drawGlyphs(cells, x, y, height, color);
}

void Renderer2D::wrappedText(
    const std::string& value, float x, float y, float width, int height, Color color, int maxLines) {
    std::istringstream paragraphs(hudGlyphs(value));
    std::string paragraph;
    int row = 0;
    while (row < maxLines && std::getline(paragraphs, paragraph)) {
        std::istringstream words(paragraph);
        std::string line, word;
        while (words >> word) {
            const std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && textWidth(candidate, height) > width) {
                drawGlyphs(line, x, y + row * (height + 9.0f), height, color);
                if (++row == maxLines) {
                    return;
                }
                line = word;
            } else {
                line = candidate;
            }
        }
        drawGlyphs(line, x, y + row * (height + 9.0f), height, color);
        ++row;
    }
}
void Renderer2D::gradient(float x, float y, float w, float h, Color from, Color to, bool horizontal) {
    const Color right = horizontal ? to : from, left = horizontal ? from : to;
    Vertex a{x, y, 0, 0, from.r, from.g, from.b, from.a},
        b{x + w, y, 1, 0, right.r, right.g, right.b, right.a};
    Vertex c{x + w, y + h, 1, 1, to.r, to.g, to.b, to.a}, d{x, y + h, 0, 1, left.r, left.g, left.b, left.a};
    vertices.insert(vertices.end(), {a, b, c, a, c, d});
}
void Renderer2D::line(float x1, float y1, float x2, float y2, float thickness, Color color) {
    const float dx = x2 - x1, dy = y2 - y1, length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.01f) {
        return;
    }
    const float nx = -dy / length * thickness * 0.5f, ny = dx / length * thickness * 0.5f;
    Vertex a{x1 + nx, y1 + ny, 0, 0, color.r, color.g, color.b, color.a},
        b{x2 + nx, y2 + ny, 1, 0, color.r, color.g, color.b, color.a};
    Vertex c{x2 - nx, y2 - ny, 1, 1, color.r, color.g, color.b, color.a},
        d{x1 - nx, y1 - ny, 0, 1, color.r, color.g, color.b, color.a};
    vertices.insert(vertices.end(), {a, b, c, a, c, d});
}
void Renderer2D::glow(float x, float y, float radius, Color color) {
    for (int i = 0; i < 48; ++i) {
        const float a = i * 6.2831853f / 48, b = (i + 1) * 6.2831853f / 48;
        vertices.push_back({x, y, 0.5f, 0.5f, color.r, color.g, color.b, color.a});
        vertices.push_back(
            {x + std::cos(a) * radius, y + std::sin(a) * radius, 0, 0, color.r, color.g, color.b, 0});
        vertices.push_back(
            {x + std::cos(b) * radius, y + std::sin(b) * radius, 1, 1, color.r, color.g, color.b, 0});
    }
}
void Renderer2D::circle(float x, float y, float radius, Color color, float thickness) {
    for (int i = 0; i < 48; ++i) {
        const float a = i * 6.2831853f / 48, b = (i + 1) * 6.2831853f / 48;
        line(x + std::cos(a) * radius, y + std::sin(a) * radius, x + std::cos(b) * radius,
             y + std::sin(b) * radius, thickness, color);
    }
}
void Renderer2D::panel(float x, float y, float w, float h, Color accent, bool selected) {
    gradient(x, y, w, h,
             selected ? Color{0.045f, 0.095f, 0.14f, 0.96f} : Color{0.018f, 0.035f, 0.065f, 0.95f},
             {0.009f, 0.017f, 0.035f, 0.96f});
    border(x, y, w, h, selected ? accent : Color{0.12f, 0.20f, 0.29f, 0.8f});
    quad(x, y, w, selected ? 3.0f : 1.0f, {accent.r, accent.g, accent.b, selected ? 0.95f : 0.5f});
    if (selected) {
        line(x, y, x + 18, y, 3, accent);
        line(x, y, x, y + 18, 3, accent);
        line(x + w, y + h, x + w - 18, y + h, 3, accent);
        line(x + w, y + h, x + w, y + h - 18, 3, accent);
    }
}
Renderer2D::Color Renderer2D::skinColor(int skin) {
    const Color colors[] = {{0.82f, 0.9f, 1},  {0.24f, 0.87f, 1},    {1, 0.3f, 0.55f},
                            {0.35f, 1, 0.65f}, {0.68f, 0.45f, 1},    {1, 0.72f, 0.2f},
                            {0.72f, 0.94f, 1}, {0.34f, 0.47f, 0.7f}, {1, 0.27f, 0.82f}};
    return colors[std::clamp(skin, 0, 8)];
}
Renderer2D::Color Renderer2D::moduleColor(ModuleType type) {
    switch (type) {
        case ModuleType::Damage:
            return {1, 0.57f, 0.25f};
        case ModuleType::FireRate:
            return {1, 0.79f, 0.3f};
        case ModuleType::Regen:
            return {0.35f, 1, 0.69f};
        case ModuleType::Hull:
            return {0.3f, 0.8f, 1};
        case ModuleType::Armour:
            return {0.59f, 0.67f, 1};
        case ModuleType::Engine:
            return {0.7f, 0.43f, 1};
        case ModuleType::Missile:
            return {1, 0.35f, 0.63f};
        default:
            return {0.28f, 0.37f, 0.47f};
    }
}
void Renderer2D::moduleIcon(ModuleType type, float x, float y, Color color) {
    auto stroke = [&](float x1, float y1, float x2, float y2) {
        line(x + x1, y + y1, x + x2, y + y2, 3.0f, color);
    };
    switch (type) {
        case ModuleType::Damage:
            circle(x, y, 13, color, 2);
            for (int sign : {-1, 1}) {
                stroke(sign * 9.0f, 0, sign * 22.0f, 0);
                stroke(0, sign * 9.0f, 0, sign * 22.0f);
            }
            break;
        case ModuleType::FireRate:
            for (int offset : {-11, 0, 11}) {
                stroke(float(offset - 6), 12, float(offset + 6), -12);
            }
            break;
        case ModuleType::Regen:
            quad(x - 17, y - 4, 34, 8, color);
            quad(x - 4, y - 17, 8, 34, color);
            break;
        case ModuleType::Hull:
            stroke(-16, -13, 16, -13);
            stroke(16, -13, 11, 12);
            stroke(11, 12, -11, 12);
            stroke(-11, 12, -16, -13);
            stroke(-8, 0, 8, 0);
            break;
        case ModuleType::Armour:
            stroke(0, -17, 17, -11);
            stroke(17, -11, 13, 7);
            stroke(13, 7, 0, 18);
            stroke(0, 18, -13, 7);
            stroke(-13, 7, -17, -11);
            stroke(-17, -11, 0, -17);
            break;
        case ModuleType::Engine:
            for (int offset : {-8, 5}) {
                stroke(-15, float(offset + 6), 0, float(offset - 5));
                stroke(0, float(offset - 5), 15, float(offset + 6));
            }
            break;
        case ModuleType::Missile:
            stroke(-13, 5, 14, -15);
            stroke(14, -15, 8, 6);
            stroke(8, 6, -6, 12);
            stroke(-6, 12, -13, 5);
            stroke(-11, 12, -18, 19);
            break;
        default:
            break;
    }
}
void Renderer2D::equipmentSlots(const Game3D& g, float y, bool expanded) {
    const Color ink{0.91f, 0.95f, 1}, muted{0.53f, 0.65f, 0.75f};
    const float start = expanded ? 147.0f : 462.0f;
    const float width = expanded ? 310.0f : 178.0f;
    const float gap = expanded ? 28.0f : 12.0f;
    for (int i = 0; i < int(g.equipment.size()); ++i) {
        const auto& slot = g.equipment[i];
        const bool occupied = slot.type != ModuleType::None;
        const Color accent = moduleColor(slot.type);
        const float x = start + i * (width + gap);
        if (!expanded) {
            line(x, y + 3, x, y + 18, 2, occupied ? accent : muted);
            text(std::to_string(i + 1), x + 8, y + 5, 9, muted);
            text(occupied ? Game3D::moduleName(slot.type) : "LIBRE", x + 26, y + 4, 10,
                 occupied ? ink : muted);
            if (occupied) {
                text("+" + std::to_string(slot.tier), x + width - 24, y + 4, 10, accent);
            }
            continue;
        }
        panel(x, y, width, 76, accent);
        if (occupied) {
            quad(x, y, 3, 76.0f, accent);
        }
        text("RANURA " + std::to_string(i + 1), x + 15, y + 11, 10, muted);
        text(occupied ? Game3D::moduleName(slot.type) : "LIBRE", x + 15, y + 39, 16, occupied ? ink : muted);
        if (occupied) {
            text("NV " + std::to_string(slot.tier), x + width - 72, y + 11, 10, accent);
            for (int level = 0; level < Game3D::MaxModuleTier; ++level) {
                const Color bar = level < slot.tier ? accent : Color{0.10f, 0.17f, 0.22f};
                quad(x + width - 72 + level * 11, y + 32, 8, 5, bar);
            }
        }
    }
}
void Renderer2D::background(const Game3D& g, int width, int height, const camera3d::Frame* orbitCamera) {
    frameBatches = 0; // El fondo abre el fotograma y el HUD dibuja los últimos lotes.
    begin(width, height);
    glClearColor(0.002f, 0.005f, 0.012f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (nebula) {
        const bool atBase = isBaseScreen(g.phase);
        const float light = atBase ? 0.85f : 0.68f;
        if (orbitCamera) {
            // El cielo está en el infinito: solo importan la rotación y la apertura.
            glm::mat3 basis = glm::transpose(glm::mat3(orbitCamera->view));
            basis[0] /= orbitCamera->projection[0][0];
            basis[1] /= orbitCamera->projection[1][1];
            glUniformMatrix3fv(rayBasisLocation, 1, GL_FALSE, glm::value_ptr(basis));
            glUniform1i(environmentLocation, GL_TRUE);
        }
        // Recortamos la imagen al formato del corredor sin estirar sus estrellas.
        constexpr float aspect = 1280.0f / 720;
        const float u = 0.5f * (1 - std::min(1.0f, aspect / nebulaAspect));
        const float v = 0.5f * (1 - std::min(1.0f, nebulaAspect / aspect));
        quad(0, 0, 1280, 720, {light, light, light}, u, v, 1 - u, 1 - v);
        flush(nebula);
    } else {
        gradient(0, 0, 1280, 720, {0.006f, 0.016f, 0.039f, 1}, {0.002f, 0.006f, 0.017f, 1});
        glow(130, 150, 520, {0.04f, 0.38f, 0.6f, 0.13f});
        glow(1120, 470, 490, {0.35f, 0.06f, 0.58f, 0.14f});
        for (int i = 0; i < 120; ++i) {
            const float x = float((i * 277 + 91) % 1278), base = float((i * 157 + 49) % 718);
            const float y = std::fmod(base + g.uiTime * (1.5f + (i % 4)), 720.0f),
                        pulse = 0.28f + 0.22f * std::sin(g.uiTime * (0.4f + i % 3) + i);
            quad(x, y, i % 11 == 0 ? 2.0f : 1.0f, i % 11 == 0 ? 2.0f : 1.0f, {0.62f, 0.82f, 1, pulse});
            if (i % 23 == 0) {
                line(x - 3, y, x + 3, y, 1, {0.4f, 0.7f, 1, pulse * 0.5f});
                line(x, y - 3, x, y + 3, 1, {0.4f, 0.7f, 1, pulse * 0.5f});
            }
        }
    }
    if (g.phase == Phase::Menu) {
        gradient(0, 0, 860, 720, {0.003f, 0.01f, 0.025f, 0.94f}, {0.003f, 0.01f, 0.025f, 0}, true);
        circle(900, 340, 208, {0.28f, 0.8f, 0.95f, 0.29f});
        circle(900, 340, 222, {0.28f, 0.8f, 0.95f, 0.10f});
    } else if (g.phase == Phase::ShipSelect) {
        circle(640, 360, 264, {0.15f, 0.36f, 0.57f, 0.12f});
        for (int i = 0; i < 3; ++i) {
            const auto card = ui::shipCard(i);
            const bool selected = i == g.selectedShip;
            const Color accent = selected ? Color{0.24f, 0.87f, 1} : Color{0.23f, 0.39f, 0.52f};
            panel(card.x, card.y, card.w, card.h, accent, selected);
            const float center = card.x + card.w / 2;
            glow(center, 366, 100, {accent.r, accent.g, accent.b, selected ? 0.17f : 0.07f});
            circle(center, 366, 86, {accent.r, accent.g, accent.b, selected ? 0.23f : 0.11f});
            line(card.x + 16, 450, card.x + card.w - 16, 450, 1, {accent.r, accent.g, accent.b, 0.32f});
        }
    } else if (g.phase == Phase::Hangar) {
        circle(370, 365, 183, {0.18f, 0.49f, 0.68f, 0.25f});
        circle(370, 365, 204, {0.18f, 0.49f, 0.68f, 0.09f});
        line(155, 510, 585, 510, 1, {0.18f, 0.49f, 0.68f, 0.35f});
    }
    finish();
}
void Renderer2D::bossWaveBar(const Game3D& g) {
    const auto& wave = g.bossWave;
    if (wave.phase == BossWavePhase::Rest) {
        return;
    }
    constexpr float x = 1000.0f, y = 62.0f, width = 248.0f, height = 8.0f;
    const auto position = [&](float latitude) {
        return x + width * (0.5f + 0.5f * latitude / BossOrbit::MaxElevation);
    };
    const bool belt = wave.pattern == BossWavePattern::EquatorialBelt;
    const float hull = std::asin(std::clamp(Game3D::PlayerRadius / g.orbit.radius, 0.0f, 1.0f));
    const float limit = wave.edgeLatitude() + (belt ? hull : -hull);
    const Color safe{0.19f, 0.68f, 0.44f}, danger{0.92f, 0.27f, 0.26f};
    quad(x - 2, y - 2, width + 4, height + 4, {0.015f, 0.025f, 0.045f, 0.9f});
    quad(x, y, width, height, safe);
    auto redZone = [&](float left, float right) {
        quad(left, y, right - left, height, danger);
        for (float mark = left + 2; mark + 4 < right; mark += 10) {
            line(mark, y + height - 1, mark + 4, y + 1, 1, {0.38f, 0.06f, 0.08f, 0.75f});
        }
    };
    if (belt) {
        redZone(position(-limit), position(limit));
    } else {
        redZone(x, position(-limit));
        redZone(position(limit), x + width);
    }
    const float pilot = position(g.orbit.elevation);
    quad(pilot - 2.5f, y - 3, 5, height + 6, {0.04f, 0.05f, 0.07f});
    quad(pilot - 1, y - 3, 2, height + 6, {1, 1, 1});
}

void Renderer2D::cockpitRadar(const Game3D& g, const Enemy* aligned) {
    constexpr float cx = 110.0f, cy = 556.0f, r = 64.0f, range = 32.0f;
    const Color grid{0.23f, 0.58f, 0.64f, 0.65f}, ink{0.77f, 0.97f, 0.99f};
    glow(cx, cy, r * 1.46f, {0.006f, 0.03f, 0.055f, 0.98f});
    circle(cx, cy, r, grid, 1.3f);
    circle(cx, cy, r * 0.5f, {0.24f, 0.44f, 0.53f, 0.52f});
    line(cx - r, cy, cx + r, cy, 1, grid);
    line(cx, cy - r, cx, cy + r, 1, grid);
    text("RADAR", cx, cy - r - 19, 10, ink, true);
    const auto axes = g.shipAxes();
    auto contact = [&](FlightVector world, bool gate, bool threat) {
        const auto v = axes.toLocal(world.x - g.player.x, world.y - g.player.y, world.z - g.playerZ);
        // Planta relativa al piloto: delante arriba. El tallo indica altura local.
        const float scale = (r - 9.0f) / std::max(range, std::hypot(v.x, v.y));
        const float x = cx + v.x * scale, y = cy - v.y * scale;
        const float z = std::clamp(v.z * scale, -7.0f, 7.0f);
        Color color{0.58f, 0.81f, 0.91f};
        if (gate) {
            color = {0.29f, 1.0f, 0.87f};
        } else if (threat) {
            color = {1.0f, 0.47f, 0.20f};
        }
        if (std::abs(z) > 1.0f) {
            line(x, y, x, y - z, 1, color);
        }
        if (gate) {
            line(x - 4, y - z, x, y - z - 4, 1.6f, color);
            line(x, y - z - 4, x + 4, y - z, 1.6f, color);
            line(x + 4, y - z, x, y - z + 4, 1.6f, color);
            line(x, y - z + 4, x - 4, y - z, 1.6f, color);
        } else {
            const float size = threat ? 3.5f : 2.25f;
            quad(x - size * 0.5f, y - z - size * 0.5f, size, size, color);
        }
        return Vec2{x, y - z};
    };
    std::optional<Vec2> targetMark;
    if (g.stage == Stage::Evasion) {
        if (const auto* gate = g.nextMeteorOpening()) {
            contact({gate->openingCenter.x, gate->pos.y, gate->openingCenter.y}, true, false);
        }
    } else {
        for (const auto& e : g.enemies) {
            if (!e.alive || e.timer < 0.0f) {
                continue;
            }
            const auto blip =
                contact({e.pos.x, e.pos.y, e.z}, false,
                        e.type == 2 || e.phase == EnemyPhase::Diving || e.phase == EnemyPhase::Warning);
            if (&e == aligned) {
                targetMark = blip;
            }
        }
    }
    line(cx - 4, cy + 3, cx, cy - 4, 1.7f, ink);
    line(cx, cy - 4, cx + 4, cy + 3, 1.7f, ink);
    if (targetMark) {
        // Pintar al final evita que otro contacto del bloque tape el blanco de la mira.
        const Color lockColor{1.0f, 0.82f, 0.30f};
        circle(targetMark->x, targetMark->y, 5.0f, {0.015f, 0.033f, 0.05f}, 3.5f);
        circle(targetMark->x, targetMark->y, 5.0f, lockColor, 1.6f);
        quad(targetMark->x - 1.5f, targetMark->y - 1.5f, 3.0f, 3.0f, {1.0f, 0.97f, 0.65f});
    }
    constexpr float barY = 650.0f;
    text("DERIVA", cx, 630, 9, ink, true);
    line(cx - 48, barY, cx + 48, barY, 1.5f, grid);
    line(cx, barY - 4, cx, barY + 4, 1.25f, grid);
    const float mark = cx + 48.0f * std::clamp(g.flightVelocity.x / g.flightSpeedLimit(), -1.0f, 1.0f);
    if (std::abs(mark - cx) > 1.0f) {
        line(cx, barY, mark, barY, 2.5f, {0.24f, 0.83f, 0.96f});
    }
    quad(mark - 1.75f, barY - 4, 3.5f, 8, ink);
    if (std::abs(g.lateralThrust) > 0.01f) {
        const float port = cx + (g.lateralThrust > 0.0f ? -56.0f : 56.0f);
        quad(port - 2, barY - 4, 4, 8, {0.23f, 0.85f, 1.0f});
    }
}

void Renderer2D::edgeWarnings(const Game3D& game, const camera3d::Frame& frame) {
    for (const auto& contact : offscreenContacts(game, frame)) {
        if (!contact.priority) {
            break;
        }
        const glm::vec2 dir = contact.direction, side(-dir.y, dir.x);
        const Color ink = contact.attacking ? Color{1.0f, 0.56f, 0.20f} : Color{0.68f, 0.83f, 0.93f};
        auto chevron = [&](glm::vec2 tip, float thickness, Color color) {
            const glm::vec2 base = tip - 10.0f * dir, a = base + 6.0f * side, b = base - 6.0f * side;
            line(a.x, a.y, tip.x, tip.y, thickness, color);
            line(tip.x, tip.y, b.x, b.y, thickness, color);
        };
        auto mark = [&](glm::vec2 tip) {
            chevron(tip, 5.0f, {0.035f, 0.04f, 0.07f, 0.93f});
            chevron(tip, 2.4f, ink);
        };
        mark(contact.point);
        if (contact.behind) {
            mark(contact.point - dir * 7.0f);
        }
    }
}
void Renderer2D::overlay(
    const Game3D& g, int width, int height, Vec2 sight, const Enemy* aligned, const camera3d::Frame& frame) {
    begin(width, height);
    const Color whiteC{0.91f, 0.95f, 1}, yellow{1, 0.78f, 0.28f}, red{1, 0.3f, 0.35f}, cyan{0.25f, 0.87f, 1},
        green{0.35f, 1, 0.69f}, muted{0.48f, 0.61f, 0.72f};
    const char* ships[] = {"FLECHA", "DELTA", "DOBLE MOTOR"};
    auto button = [&](ui::Rect box, const std::string& label, Color color, int size, bool primary = false) {
        panel(box.x, box.y, box.w, box.h, color, primary);
        text(label, box.x + box.w / 2, box.y + (box.h - size) / 2, size, color, true);
    };
    const bool base = isBaseScreen(g.phase);
    const bool hard = g.profile.difficulty == Difficulty::Hard;
    const Color modeColor = hard ? yellow : cyan;
    const char* modeName = hard ? u8"DIFÍCIL" : "NORMAL";
    if (base) {
        text("VGI / TRABAJO FINAL", 42, 28, 10, muted);
        text(u8"CRÉDITOS  " + std::to_string(g.profile.credits), 995, 28, 12, yellow);
        line(42, 50, 1238, 50, 1, {0.15f, 0.31f, 0.43f, 0.7f});
        text("PERFIL LOCAL", 42, 686, 8, muted);
        text("MEJOR SECTOR  " + std::to_string(g.profile.bestLevel), 1000, 686, 8, cyan);
    }
    if (g.phase == Phase::Menu) {
        if (titleTexture) {
            // La máscara se dibuja dos veces en el VAO del HUD. El pequeño
            // desplazamiento de la primera capa da relieve al rótulo.
            constexpr float titleHeight = 65.0f;
            constexpr float titleX = 110.0f, titleY = 103.0f;
            const float titleWidth = titleHeight * titleAspect;
            flush();
            quad(titleX + 2.0f, titleY + 5.0f, titleWidth, titleHeight, {0.12f, 0.47f, 0.61f, 0.84f});
            quad(titleX, titleY, titleWidth, titleHeight, {0.98f, 0.96f, 0.88f});
            flush(titleTexture);
        } else {
            text("GALAGA 3D", 112, 103, 64, whiteC);
        }
        text("Rogue Sectors", 115, 185, 19, cyan);
        line(113, 228, 516, 228, 1, {0.22f, 0.51f, 0.59f, 0.6f});
        quad(113, 227, 50, 3, yellow);
        const char* actions[ui::HomeCount] = {"Iniciar partida", "Hangar", "Ajustes", "Salir"};
        for (int i = 0; i < ui::HomeCount; ++i) {
            const auto row = ui::homeButton(i);
            const bool focused = g.menuFocus == i;
            panel(row.x, row.y, row.w, row.h, focused ? yellow : muted, focused);
            if (focused) {
                quad(row.x, row.y, 4, row.h, yellow);
            }
            text(actions[i], row.x + 26, row.y + 18, 19, focused ? whiteC : Color{0.73f, 0.82f, 0.89f});
            if (focused) {
                text(">", row.x + row.w - 35, row.y + 18, 19, yellow);
            }
        }
        text("Clic para abrir  /  Flechas e Intro", 112, 569, 12, muted);
        text(ships[g.selectedShip], 900, 588, 23, whiteC, true);
        text(Game3D::skinName(g.currentSkin()), 900, 623, 13, cyan, true);
    } else if (g.phase == Phase::Settings) {
        gradient(171, 69, 938, 574, {0.006f, 0.018f, 0.043f, 0.96f}, {0.005f, 0.013f, 0.028f, 0.95f});
        text("Ajustes de sonido", 212, 101, 38, whiteC);
        text("Arriba y abajo para elegir  /  Izquierda y derecha para ajustar", 212, 164, 13, muted);
        for (int i : {ui::Music, ui::Effects}) {
            const auto row = ui::audioRow(i);
            const auto bar = ui::volumeTrack(i);
            const int volume = i == ui::Music ? g.profile.audio.music : g.profile.audio.effects;
            const bool focus = g.settingsFocus == i;
            panel(row.x, row.y, row.w, row.h, focus ? cyan : muted, focus);
            text(i == ui::Music ? u8"Música" : "Efectos", row.x + 24, row.y + 29, 20, whiteC);
            button(ui::lessVolume(i), "-", cyan, 21);
            button(ui::moreVolume(i), "+", cyan, 21);
            const float end = bar.x + bar.w * volume / 100.0f, middle = bar.y + bar.h / 2;
            quad(bar.x, middle - 3, bar.w, 6, {0.12f, 0.22f, 0.30f});
            quad(bar.x, middle - 3, end - bar.x, 6, cyan);
            quad(end - 4, middle - 10, 8, 20, whiteC);
            text(std::to_string(volume) + "%", 990, row.y + 29, 19, whiteC, true);
        }
        const auto mute = ui::audioRow(ui::Mute);
        panel(mute.x, mute.y, mute.w, mute.h, cyan, g.settingsFocus == ui::Mute);
        text("Silencio general", mute.x + 24, mute.y + 18, 19, whiteC);
        text(u8"M silencia el juego sin cambiar el volumen", mute.x + 24, mute.y + 48, 12, muted);
        const Color muteColor = g.profile.audio.muted ? yellow : muted;
        text(g.profile.audio.muted ? "ACTIVADO" : "DESACTIVADO", 934, mute.y + 29, 16, muteColor, true);
        button(ui::audioBack, "[ESC]  VOLVER", whiteC, 16, g.settingsFocus == ui::Back);
    } else if (g.phase == Phase::ShipSelect) {
        text("Elige tu nave", 640, 76, 37, whiteC, true);
        button(ui::selectorBack, u8"[ESC]  MENÚ", whiteC, 12);
        text("DIFICULTAD", 380, 168, 13, muted, true);
        button(ui::difficultyButton(0), "NORMAL", hard ? muted : cyan, 16, !hard);
        button(ui::difficultyButton(1), u8"DIFÍCIL", hard ? yellow : muted, 16, hard);
        text(hard ? u8"AMENAZA 2. NAVES MÁS RESISTENTES Y HASTA DOS DISPAROS POR SALVA."
                  : "AMENAZA 1. LAS NAVES EMPIEZAN DISPARANDO DE UNA EN UNA.",
             640, 205, 13, whiteC, true);
        for (int i = 0; i < 3; ++i) {
            const auto card = ui::shipCard(i);
            const float center = card.x + card.w / 2;
            const bool selected = i == g.selectedShip;
            text("[" + std::to_string(i + 1) + "]", card.x + 14, card.y + 15, 12, selected ? cyan : muted);
            if (selected) {
                text("SELECCIONADA", card.x + 123, card.y + 18, 10, cyan);
            }
            text(ships[i], center, 461, 17, selected ? whiteC : muted, true);
            text(Game3D::skinName(g.profile.selectedSkins[i]), center, 486, 9,
                 skinColor(g.profile.selectedSkins[i]), true);
        }
        text("Clic o flechas para elegir nave  /  Tab para cambiar la dificultad", 640, 519, 12, muted, true);
        button(ui::launch, "[ENTER]  DESPEGAR CON " + std::string(ships[g.selectedShip]), cyan, 16, true);
        button(ui::hangar, "[H]  HANGAR", whiteC, 12);
        button(ui::slots, "[T]  SORTEO DE PINTURAS", yellow, 12);
        text(u8"A/D IMPULSO Y FRENO   FLECHAS GIRAR   RATÓN APUNTAR   CLIC DISPARAR   C CABINA   P PAUSA",
             640, 677, 11, muted, true);
    } else if (g.phase == Phase::Hangar) {
        text("HANGAR", 105, 85, 40, whiteC);
        text("ELIGE UNA PINTURA PARA CADA NAVE", 107, 145, 11, muted);
        button(ui::previousShip, "<", cyan, 17);
        button(ui::nextShip, ">", cyan, 17);
        text(ships[g.selectedShip], 370, 193, 20, whiteC, true);
        text(Game3D::skinName(g.currentSkin()), 370, 541, 18, skinColor(g.currentSkin()), true);
        text(std::string("[TAB]  DIFICULTAD  ") + modeName, 370, 568, 13, modeColor, true);
        text("PINTURAS", 740, 192, 15, whiteC);
        int unlocked = 0;
        for (int skin = 0; skin < Game3D::SkinCount; ++skin) {
            const auto box = ui::paint(skin);
            const float x = box.x, y = box.y;
            const bool owned = g.skinUnlocked(skin), selected = skin == g.currentSkin();
            if (owned) {
                ++unlocked;
            }
            const Color color = skinColor(skin);
            panel(x, y, 132, 69, color, selected);
            if (owned) {
                quad(x + 13, y + 12, 22, 12, color);
                quad(x + 39, y + 12, 8, 12, {color.r * 0.4f, color.g * 0.4f, color.b * 0.4f});
            } else {
                border(x + 14, y + 12, 18, 14, {0.2f, 0.27f, 0.34f});
                line(x + 17, y + 10, x + 29, y + 24, 2, {0.2f, 0.27f, 0.34f});
            }
            text(Game3D::skinName(skin), x + 12, y + 41, 8, owned ? whiteC : muted);
            if (selected) {
                quad(x + 118, y + 12, 5, 5, cyan);
            }
        }
        text(std::to_string(unlocked) + " / " + std::to_string(Game3D::SkinCount) + " DESBLOQUEADAS", 740,
             499, 11, cyan);
        text("CLIC O Q / E PARA EQUIPAR UNA PINTURA", 740, 534, 11, whiteC);
        text("LAS PINTURAS SOLO CAMBIAN EL COLOR", 740, 565, 9, muted);
        button(ui::hangarSlots, "[T]  SORTEO DE PINTURAS", yellow, 13);
        button(ui::hangarLaunch, "[ENTER]  DESPEGAR CON " + std::string(ships[g.selectedShip]), cyan, 15,
               true);
        button(ui::hangarBack, "[ESC]  VOLVER", whiteC, 10);
    } else if (g.phase == Phase::Slots) {
        text("SORTEO ORBITAL", 640, 92, 38, whiteC, true);
        text(u8"GASTA CRÉDITOS DEL JUEGO PARA CONSEGUIR PINTURAS", 640, 157, 11, muted, true);
        text("GIRO  " + std::to_string(Game3D::SlotCost) + u8" CRÉDITOS", 640, 198, 14, yellow, true);
        for (int i = 0; i < 3; ++i) {
            const float x = 235 + i * 280.0f;
            panel(x, 252, 250, 222, {0.27f, 0.45f, 0.66f}, false);
            const float stop = 0.75f + i * 0.6f;
            const bool rolling = g.slotSpinning && g.slotTime < stop;
            const int value =
                rolling ? (g.reels[i] + int(g.uiTime * (18.0f + i * 3))) % Game3D::SkinCount : g.reels[i];
            const Color color = skinColor(value);
            const float wiggle = rolling ? std::sin(g.uiTime * 34.0f + i) * 6.0f : 0;
            glow(x + 125, 347, 92, {color.r, color.g, color.b, 0.17f});
            circle(x + 125, 343 + wiggle, 40, color, 2);
            line(x + 102, 364 + wiggle, x + 125, 317 + wiggle, 3, color);
            line(x + 125, 317 + wiggle, x + 148, 364 + wiggle, 3, color);
            line(x + 112, 347 + wiggle, x + 138, 347 + wiggle, 2, color);
            text("0" + std::to_string(value + 1), x + 125, 404, 13, whiteC, true);
            text(Game3D::skinName(value), x + 125, 438, 11, color, true);
            quad(x + 12, 274, 226, 1, {0.13f, 0.24f, 0.36f, 0.7f});
        }
        button(ui::spin, g.slotSpinning ? "GIRANDO" : "[ENTER / ESPACIO]  GIRAR",
               g.slotSpinning ? muted : yellow, 17, !g.slotSpinning);
        if (!g.slotSpinning && !g.statusMessage.empty()) {
            wrappedText(g.statusMessage, 245, 561, 790, 13, g.slotRewardSkin >= 0 ? green : cyan, 2);
        } else {
            text(u8"CONSIGUES CRÉDITOS AL SUPERAR SECTORES", 640, 564, 10, muted, true);
        }
        text(u8"UNA PINTURA NUEVA CADA TRES GIROS COMO MÁXIMO HASTA COMPLETAR LA COLECCIÓN", 640, 614, 10,
             muted, true);
        button(ui::slotsHangar, "[H]  IR AL HANGAR", g.slotSpinning ? muted : whiteC, 11);
        button(ui::slotsBack, "[ESC]  VOLVER", g.slotSpinning ? muted : whiteC, 11);
    } else if (g.phase == Phase::Upgrade) {
        const int offerCount =
            int(g.offers.size() - std::count(g.offers.begin(), g.offers.end(), ModuleType::None));
        quad(0, 0, 1280, 720, {0.002f, 0.009f, 0.023f, 0.91f});
        text("SECTOR " + std::to_string(g.level) + " COMPLETADO", 147, 42, 13, cyan);
        text("+" + std::to_string(g.lastRewardCredits) + u8" CRÉDITOS", 957, 42, 13, yellow);
        line(147, 70, 1133, 70, 1, {0.15f, 0.31f, 0.43f});
        text(offerCount ? "ELIGE UNA MEJORA" : u8"EQUIPO AL MÁXIMO", 640, 91, 33, whiteC, true);
        if (offerCount) {
            const std::string shortcuts = offerCount == 1 ? "1" : "1-" + std::to_string(offerCount);
            text("HAZ CLIC EN UNA TARJETA O PULSA " + shortcuts + ". ENTER ELIGE LA PRIMERA.", 640, 147, 12,
                 muted, true);
        } else {
            text(u8"TUS TRES MÓDULOS HAN ALCANZADO EL NIVEL " + std::to_string(Game3D::MaxModuleTier) + ".",
                 640, 154, 14, green, true);
        }
        for (int i = 0; i < offerCount; ++i) {
            const auto type = g.offers[i];
            const int slot = g.moduleDestination(type);
            const int current = g.modulePower(type);
            const auto card = ui::upgradeCard(i, offerCount);
            const Color accent = moduleColor(type);
            const float x = card.x, y = card.y, middle = x + card.w * 0.5f;
            panel(x, y, card.w, card.h, accent);
            quad(x, y, card.w, 3, accent);
            text("[" + std::to_string(i + 1) + "]", x + 19, y + 19, 13, whiteC);
            text(current ? "SUBIR DE NIVEL" : "INSTALAR", x + 61, y + 21, 10, accent);
            glow(middle, y + 91, 62, {accent.r, accent.g, accent.b, 0.15f});
            circle(middle, y + 91, 31, {accent.r, accent.g, accent.b, 0.55f});
            moduleIcon(type, middle, y + 91, accent);
            text(Game3D::moduleName(type), middle, y + 139, 20, whiteC, true);
            wrappedText(Game3D::moduleDescription(type), x + 23, y + 181, card.w - 46, 13, whiteC, 3);
            line(x + 19, y + 255, x + card.w - 19, y + 255, 1, {0.17f, 0.27f, 0.36f});
            text("RANURA " + std::to_string(slot + 1), x + 20, y + 272, 11, muted);
            const std::string level =
                current ? std::to_string(current) + " > " + std::to_string(current + 1) : "1";
            text("NIVEL " + level, x + 148, y + 271, 12, accent);
        }
        const float loadoutY = offerCount ? 545.0f : 330.0f;
        text("EQUIPO DE LA NAVE", 147, loadoutY - 28, 13, whiteC);
        text(u8"CADA MÓDULO CONSERVA SU RANURA HASTA EL FINAL DE LA PARTIDA.", 590, loadoutY - 24, 10, muted);
        equipmentSlots(g, loadoutY, true);
        const auto button = ui::continueUpgrade;
        panel(button.x, button.y, button.w, button.h, cyan, !offerCount);
        text(offerCount ? "ESPACIO  /  SEGUIR SIN MEJORAR" : "ENTER O ESPACIO  /  CONTINUAR",
             button.x + button.w / 2, button.y + 15, 14, whiteC, true);
    } else {
        gradient(0, 0, 1280, 48, {0.007f, 0.015f, 0.03f, 0.92f}, {0.007f, 0.015f, 0.03f, 0.48f});
        quad(24, 47, 1232, 1, {0.2f, 0.51f, 0.65f, 0.3f});
        text("PUNTOS  " + std::to_string(g.score), 26, 18, 12, whiteC);
        if (g.multiplier > 1) {
            text("X" + std::to_string(g.multiplier), 182, 19, 10, yellow);
        }
        if (g.rogueMode) {
            text(std::string(modeName) + "  /  AMENAZA " + std::to_string(g.threatCycle()), 278, 19, 10,
                 modeColor);
        }
        std::string stage = "ACORAZADO";
        if (g.stage == Stage::Combat) {
            stage = u8"FORMACIÓN";
        }
        if (g.stage == Stage::Evasion) {
            stage = "CORREDOR";
        }
        const std::string level =
            g.rogueMode ? "SECTOR " + std::to_string(g.level) : "OLEADA " + std::to_string(g.wave);
        text(level + "   /   " + stage, 640, 16, 14, whiteC, true);
        const char* weapons[] = {"SIMPLE", "DOBLE", "TRIPLE", "MISIL"};
        text(u8"CRÉDITOS  " + std::to_string(g.profile.credits), 963, 19, 10, yellow);
        text(g.stage == Stage::Evasion ? "CABINA"
                                       : "ARMA  " + std::string(weapons[std::clamp(int(g.weapon), 0, 3)]),
             1130, 19, 10, whiteC);
        if (g.stage == Stage::Boss) {
            quad(513, 53, 254, 4, {0.22f, 0.10f, 0.13f});
            quad(513, 53, 254.0f * std::max(0, g.bossHealth) / std::max(1, g.bossMaxHealth), 4, red);
        }
        if (g.stage == Stage::Evasion) {
            std::ostringstream progress;
            progress << "RESISTE  " << std::max(0, int(std::ceil(g.stageDuration - g.stageTime))) << " S";
            if (const auto* gate = g.nextMeteorOpening()) {
                progress << "     PASO  " << std::fixed << std::setprecision(2) << gate->openingRadius * 2.0f;
            }
            text(progress.str(), 640, 58, 11, cyan, true);
        } else if (g.stage == Stage::Combat) {
            std::string contacts = "HOSTILES  " + std::to_string(g.remaining());
            if (g.rogueMode) {
                contacts = std::string(g.formationName()) + "    /    " + contacts;
            }
            text(contacts, 640, 57, 10, muted, true);
        }
        gradient(0, 669, 1280, 51, {0.007f, 0.015f, 0.03f, 0.40f}, {0.007f, 0.015f, 0.03f, 0.88f});
        if (g.rogueMode) {
            const bool regen =
                g.health < g.maxHealth && g.health > 0 && g.regenDelay <= 0 && g.phase == Phase::Playing;
            const float ratio = std::clamp(g.health / std::max(1.0f, g.maxHealth), 0.0f, 1.0f);
            Color hp = cyan;
            if (ratio < 0.3f) {
                hp = red;
            } else if (regen) {
                hp = green;
            }
            text("VIDA  " + std::to_string(int(std::ceil(g.health))) + " / " +
                     std::to_string(int(g.maxHealth)),
                 26, 682, 11, whiteC);
            quad(26, 701, 177, 5, {0.14f, 0.22f, 0.26f});
            quad(26, 701, 177 * ratio, 5, hp);
            if (g.health < g.maxHealth && g.health > 0) {
                const auto label = regen ? u8"REGENERANDO"
                                         : u8"REGEN  " + std::to_string(int(std::ceil(g.regenDelay))) + " S";
                text(label, 221, 684, 9, regen ? green : muted);
            }
            equipmentSlots(g, 681, false);
        } else {
            text("VIDAS  " + std::to_string(g.lives), 26, 682, 12, cyan);
        }
        edgeWarnings(g, frame);
        if (g.phase == Phase::Playing && g.cockpitView()) {
            cockpitRadar(g, aligned);
        }
        if (g.phase == Phase::Playing && g.stage != Stage::Evasion && (g.sightAim() || g.formationOrbit())) {
            const Color mark = aligned ? yellow : cyan;
            const float reach = g.cockpitView() ? 15.0f : 9.0f;
            const auto crosshair = [&](float width, Color color) {
                line(sight.x - reach, sight.y, sight.x - 4, sight.y, width, color);
                line(sight.x + 4, sight.y, sight.x + reach, sight.y, width, color);
                line(sight.x, sight.y - reach, sight.x, sight.y - 4, width, color);
                line(sight.x, sight.y + 4, sight.x, sight.y + reach, width, color);
            };
            const Color outline{0.025f, 0.045f, 0.055f, 0.92f};
            if (g.cockpitView() && aligned) {
                circle(sight.x, sight.y, 10.0f, outline, 3.8f);
                circle(sight.x, sight.y, 10.0f, mark, 1.4f);
            }
            crosshair(4.0f, outline);
            crosshair(1.7f, mark);
        }
        if (g.orbitalFight()) {
            text("RADIO " + std::to_string(int(std::round(g.orbit.radius))), 782, 52, 9, muted);
            if (g.phase == Phase::Playing) {
                bossWaveBar(g);
                if (g.bossWave.phase == BossWavePhase::Rest &&
                    g.enemies.front().phase == EnemyPhase::Warning) {
                    text("SALVA INMINENTE", 640, 71, 11, yellow, true);
                }
            }
        }
        if (g.stage != Stage::Evasion) {
            const std::string special =
                g.specialCooldown <= 0 ? "Q  MISIL"
                                       : "Q  " + std::to_string(int(std::ceil(g.specialCooldown))) + " S";
            text(special, 1130, 685, 10, g.specialCooldown <= 0 ? yellow : muted);
        }
        if (g.stageTime < 2.5f && g.phase == Phase::Playing && !g.orbitalFight()) {
            const char* approach = g.stage == Stage::Evasion ? "ATRAVIESA LAS MARCAS AZULES"
                                   : g.stage == Stage::Boss  ? u8"ACORAZADO EN APROXIMACIÓN"
                                                             : u8"CONTACTOS EN APROXIMACIÓN";
            if (g.rogueMode && g.stage == Stage::Combat && g.level > 1) {
                const CombatPace pace(g);
                std::ostringstream line;
                if (g.wave == 1) {
                    line << "NUEVO CICLO   /   ";
                }
                line << "VELOCIDAD +" << int(std::round((pace.speed - 1.0f) * 100.0f))
                     << "%   /   SALVAS CADA " << std::fixed << std::setprecision(1) << pace.volleyInterval()
                     << " S";
                auto message = line.str();
                std::replace(message.begin(), message.end(), '.', ',');
                text(message, 640, 86, 12, yellow, true);
            } else {
                text(approach, 640, 86, 11, yellow, true);
            }
        }
        if (g.damageFlash > 0 && g.phase == Phase::Playing) {
            const Color damage{1, 0.17f, 0.24f, 0.75f * std::min(1.0f, g.damageFlash / 0.35f)};
            quad(0, 48, 1280, 4, damage);
            quad(0, 714, 1280, 6, damage);
            quad(0, 52, 4, 662, damage);
            quad(1276, 52, 4, 662, damage);
        }
        if (g.phase == Phase::Paused || g.phase == Phase::Victory || g.phase == Phase::Defeat) {
            quad(0, 48, 1280, 672, {0.001f, 0.004f, 0.012f, 0.78f});
            panel(280, 170, 720, 380, g.phase == Phase::Defeat ? red : cyan, true);
            const char* title = u8"INCURSIÓN TERMINADA";
            if (g.phase == Phase::Paused) {
                title = "EN PAUSA";
            }
            if (g.phase == Phase::Victory) {
                title = "SECTOR LIBERADO";
            }
            text(title, 640, 208, 28, g.phase == Phase::Defeat ? red : whiteC, true);
            if (g.phase == Phase::Paused) {
                const char* controls = "WASD / FLECHAS  VOLAR";
                if (g.formationOrbit()) {
                    controls = u8"WASD MOVER   FLECHAS O MAYÚS+WASD GIRAR   R/F DISTANCIA";
                } else if (g.orbitalFight()) {
                    controls = u8"WASD ORBITAR   FLECHAS O MAYÚS+WASD GIRAR   R/F DISTANCIA";
                }
                text(controls, 640, 268, 13, whiteC, true);
                text(g.stage == Stage::Evasion ? u8"A/D IMPULSO LATERAL Y CONTRAFRENO"
                                               : u8"A/D IMPULSO Y CONTRAFRENO     C CABINA / VISTA EXTERIOR",
                     640, 293, 10, cyan, true);
                text(g.stage == Stage::Evasion
                         ? u8"BUSCA LOS HUECOS. LAS ARMAS ESTÁN EN ESPERA."
                         : u8"RATÓN APUNTAR   CLIC IZQ. O ESPACIO DISPARAR   1-4 ARMAS   Q MISIL",
                     640, 314, 11, muted, true);
                button(ui::resume, "[P]  REANUDAR", cyan, 17, true);
                button(ui::pauseSettings, "[O]  AJUSTES", whiteC, 17);
                button(ui::abandon, u8"[ESC]  VOLVER AL MENÚ", whiteC, 14);
                text(u8"SE REINICIA EL EQUIPO. CONSERVAS TUS PINTURAS Y CRÉDITOS.", 640, 497, 9, muted, true);
            } else {
                text("SECTOR " + std::to_string(g.level) + "    PUNTOS " + std::to_string(g.score), 640, 282,
                     17, whiteC, true);
                text("BAJAS " + std::to_string(g.kills) + "    TIEMPO " + std::to_string(int(g.time)) + " S",
                     640, 323, 12, muted, true);
                text(u8"CRÉDITOS EN EL HANGAR  " + std::to_string(g.profile.credits), 640, 365, 12, yellow,
                     true);
                text(u8"R  NUEVA INCURSIÓN", 640, 430, 19, cyan, true);
                text("ESC  VOLVER A LA BASE", 640, 495, 11, whiteC, true);
            }
        }
    }
    finish();
}
}
