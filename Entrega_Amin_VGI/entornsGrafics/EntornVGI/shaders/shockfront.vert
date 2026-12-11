#version 330 core
uniform mat4 viewProjection;
uniform vec3 center;
uniform vec4 wave;       // Radio de la simulación, reloj, intensidad y patrón polar.
uniform ivec2 grid;
uniform vec2 latitudes;
out vec3 surfaceDir;
out vec3 worldPos;
out float latitude;
void main() {
    float longitude = 6.2831853 * float(gl_VertexID / 2) / float(grid.x);
    float row = float(gl_InstanceID + gl_VertexID % 2) / float(grid.y);
    latitude = mix(latitudes.x, latitudes.y, row);
    float parallel = cos(latitude);
    surfaceDir = vec3(parallel*cos(longitude), parallel*sin(longitude), sin(latitude));
    // Los pliegues miden menos que el semiancho físico del frente (0,28).
    float fold = parallel * (.065*sin(5.0*longitude + 8.0*latitude + .7*wave.y)
                           + .035*sin(11.0*longitude - 16.0*latitude - .4*wave.y));
    worldPos = center + surfaceDir * (wave.x + fold);
    gl_Position = viewProjection * vec4(worldPos,1);
}
