#version 330

in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float rotation;

void main() {
    vec2 p = fragTexCoord * 2.0 - 1.0;
    float radiusSquared = dot(p, p);
    if (radiusSquared >= 1.0) {
        discard;
    }

    float z = sqrt(1.0 - radiusSquared);
    vec3 normal = vec3(p, z);
    float c = cos(rotation);
    float s = sin(rotation);
    vec3 terrain = vec3(p.x * c - z * s, p.y, p.x * s + z * c);

    float warp = sin(terrain.x * 7.0 + terrain.z * 4.0) * 0.7 +
                 sin(terrain.y * 5.0 - terrain.x * 3.0);
    float land = sin(terrain.y * 9.0 + terrain.z * 5.0 + warp) +
                 cos(terrain.x * 12.0 - terrain.y * 4.0 + warp);
    float dust = sin(terrain.y * 29.0 + warp * 2.0 + terrain.x * 3.0) * 0.07 +
                 sin(terrain.x * 47.0 + terrain.z * 31.0) * cos(terrain.y * 54.0 + warp * 3.0) * 0.025;
    vec3 ocean = vec3(109.0, 134.0, 131.0) / 255.0;
    vec3 rock = vec3(186.0, 146.0, 109.0) / 255.0;
    vec3 surface = mix(ocean, rock, clamp(0.5 + 0.31 * land + dust, 0.0, 1.0));

    float sunlight = max(0.0, dot(normal, vec3(-0.50, -0.35, 0.65)));
    surface = mix(vec3(9.0, 21.0, 27.0) / 255.0, surface, 0.13 + 0.87 * sunlight);
    float haze = (1.0 - z) * (1.0 - z) * (0.19 + sunlight * 0.70);
    surface = mix(surface, vec3(184.0, 212.0, 197.0) / 255.0, haze);
    float coverage = smoothstep(0.0, max(fwidth(radiusSquared), 0.001), 1.0 - radiusSquared);
    finalColor = vec4(surface, coverage) * fragColor;
}
