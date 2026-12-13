#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec4 vertexColor;
in vec2 surfaceMaterial;
in vec3 localPosition;
uniform vec3 eye;
uniform vec4 tint;
uniform vec3 skinColor;
uniform vec3 skinAccent;
uniform float skinAmount;
uniform int skinPattern;
uniform float cockpitThrust;

// GL-6, pp. 18, 38 and 49-52. Lighting is evaluated in world coordinates.
struct Light {
    vec4 position; // w=0 for the directional light used by this scene.
    vec3 diffuse;
    vec3 specular;
};
struct Material {
    vec3 emission;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
uniform Light light;
uniform Material material;
uniform vec3 ambientLight;
uniform vec3 pulsePosition; // Fuente puntual en el mismo espacio que la normal y el ojo.
uniform vec4 pulseLight;    // RGB e intensidad. A = 0 en las pasadas sin pulso.
out vec4 outColor;
void main() {
    vec3 n = normalize(worldNormal);
    vec3 lightDirection = normalize(light.position.xyz - worldPosition * light.position.w);
    vec3 viewDirection = normalize(eye - worldPosition);
    vec3 base = vertexColor.rgb * tint.rgb;
    float painted = 0.0;
    float stripe = 0.0;
    if(skinAmount > 0.0) {
        float highest = max(vertexColor.r,max(vertexColor.g,vertexColor.b));
        float lowest = min(vertexColor.r,min(vertexColor.g,vertexColor.b));
        bool cockpit = vertexColor.b > 0.5 && vertexColor.g > vertexColor.b * 0.70 && localPosition.z > 0.08;
        bool engine = localPosition.y < -0.35 && vertexColor.r > vertexColor.g * 1.4 && vertexColor.g > vertexColor.b * 1.5;
        bool coloredPanel = highest - lowest > 0.16 && highest > 0.18;
        if (coloredPanel && !cockpit && !engine) painted = 1.0;
        float stripeFrequency = 3.0;
        if (skinPattern == 8) stripeFrequency = 4.0;
        float bands = localPosition.y * stripeFrequency + abs(localPosition.x) * 1.7;
        stripe = smoothstep(0.74,0.80,fract(bands + float(skinPattern) * 0.11));
        vec3 paint = mix(skinColor,skinAccent,stripe) * (0.67 + highest * 0.33);
        base = mix(base,paint * tint.rgb,painted * skinAmount);
    }

    vec3 emissive = material.emission * base;
    if (cockpitThrust * localPosition.x < 0.0) {
        // Una tira en cada panel del OBJ. Un impulso hacia +X enciende la de babor.
        vec3 panel = vec3(abs(localPosition.x), localPosition.yz);
        vec3 nearest = vec3(clamp(panel.x, 0.205, 0.475), 1.39, -0.34);
        vec3 offset = panel - nearest;
        float distanceSquared = dot(offset, offset);
        float lens = 1.0 - smoothstep(0.014, 0.025, sqrt(distanceSquared));
        float spill = exp(-distanceSquared / 0.010);
        emissive += sqrt(abs(cockpitThrust)) * (lens * vec3(0.52, 0.80, 0.88)
                                            + spill * vec3(0.035, 0.41, 0.51));
    }
    vec3 ambient = material.ambient * base * ambientLight;
    float cosine = max(dot(n, lightDirection), 0.0);
    vec3 diffuse = material.diffuse * base * light.diffuse * cosine;

    vec3 specular = vec3(0.0);
    if (cosine > 0.0) {
        vec3 reflected = reflect(-lightDirection, n);
        float highlight = pow(max(dot(reflected, viewDirection), 0.0), material.shininess * surfaceMaterial.y);
        specular = material.specular * base * light.specular * highlight * surfaceMaterial.x;
    }
    if (pulseLight.a > 0.0) {
        // VGI-6, pp. 16–18 y 25–28. La constante evita amplificar la luz
        // al acercarse y los otros dos términos permiten ajustar su alcance.
        vec3 toPulse = pulsePosition - worldPosition;
        float distanceSquared = dot(toPulse, toPulse);
        float d = sqrt(max(distanceSquared, 0.0001));
        vec3 direction = toPulse / d;
        float lambert = max(dot(n, direction), 0.0);
        float attenuation = pulseLight.a / (1.0 + 0.10 * d + 0.035 * distanceSquared);
        if (lambert > 0.0) {
            float alignment = max(dot(reflect(-direction, n), viewDirection), 0.0);
            float gloss = pow(alignment, material.shininess * surfaceMaterial.y);
            diffuse += material.diffuse * base * pulseLight.rgb * lambert * attenuation;
            specular += material.specular * pulseLight.rgb * gloss * surfaceMaterial.x * attenuation;
        }
    }
    float edge = pow(1.0-max(dot(n,viewDirection),0.0),2.5);
    vec3 rim = skinAmount * (skinAccent * edge * (0.10 + painted * 0.26)
               + skinColor * painted * (0.035 + stripe * 0.07));
    outColor = vec4(clamp(emissive + ambient + diffuse + specular + rim, 0.0, 1.0),
                    vertexColor.a * tint.a);
}
