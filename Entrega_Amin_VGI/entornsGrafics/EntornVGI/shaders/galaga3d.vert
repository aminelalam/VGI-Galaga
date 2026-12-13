#version 330 core
// Same locations as the course GL-3 examples and MeshVertex's interleaved VBO.
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in vec4 color;
layout(location=4) in vec2 surface;
layout(location=5) in float wingSide;
uniform float wingAngle;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
out vec3 worldPosition;
out vec3 worldNormal;
out vec4 vertexColor;
out vec2 surfaceMaterial;
out vec3 localPosition;
void main() {
    vec3 p = position;
    vec3 n = normal;
    if (wingSide != 0.0 && wingAngle != 0.0) {
        // Bisagra del hombro en coordenadas del OBJ. El ala y su placa giran juntas.
        float angle = wingSide * wingAngle;
        mat2 turn = mat2(cos(angle), sin(angle), -sin(angle), cos(angle));
        vec2 hinge = vec2(wingSide * 0.43, 0.06);
        p.xz = hinge + turn * (p.xz - hinge);
        n.xz = turn * n.xz;
    }
    vec4 world = model * vec4(p, 1.0);
    worldPosition = world.xyz;
    worldNormal = normalMatrix * n;
    vertexColor = color;
    surfaceMaterial = surface;
    localPosition = position;
    gl_Position = projection * view * world;
}
