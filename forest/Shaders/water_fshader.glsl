#version 330 core
in vec3 fragPos;      ///< world position
in vec3 waveNormal;   ///< normal of the wave surface (Recitation 08, Task 4)
in vec2 uv;           ///< texture coordinates

uniform vec3 sunDir;      ///< direction to the sun (unit length)
uniform vec3 I;           ///< sunlight
uniform vec3 I_a;         ///< ambient light
uniform vec3 viewPos;     ///< camera position
uniform float time;       ///< seconds since the start
uniform sampler2D waterTex;    ///< colour of the water
uniform sampler2D normalTex;   ///< small ripples, as a normal map
uniform samplerCube sky;       ///< the sky of Task 1 (black until then)

out vec4 color;

///--- Material of the water: dark, very shiny, and see-through
const vec3 k_s = vec3(0.9);        ///< specular colour
const float p = 300.0;             ///< specular exponent: a small, sharp highlight
const float RIPPLE = 0.5;          ///< how much the normal map tilts the normal
const float WATER_ALPHA = 0.72;    ///< opacity: 1 hides the ground under the water
const float HAZE = 0.035;          ///< the same haze as the terrain

void main() {
    vec2 uv1 = uv + vec2(0.2 * (1.0 + sin(time / 5.0)), 0.2 * (1.0 + sin(time / 10.0)));
    vec2 uv2 = uv + vec2(0.1 * (1.0 + sin(time / 2.0)), 0.1 * (1.0 + sin(time / 5.0)));
    vec2 uv3 = uv + vec2(0.05 * (1.0 + sin(time)), 0.05 * (1.0 + sin(time / 2.0)));
    vec3 waterColor = 0.5 * texture(waterTex, uv1).rgb
                    + 0.3 * texture(waterTex, uv2).rgb
                    + 0.2 * texture(waterTex, uv3).rgb;

    vec3 n = normalize(waveNormal);
    vec3 c = waterColor;
    vec3 ripple = texture(normalTex, uv * 3.0 + time * vec2(0.04, 0.03)).rgb * 2.0 - 1.0;
    n = normalize(n + RIPPLE * vec3(ripple.xy, 0.0));

    vec3 l = normalize(sunDir);
    vec3 v = normalize(viewPos - fragPos);
    vec3 h = normalize(l + v);
    c = waterColor * I_a + waterColor * I * max(dot(n, l), 0.0) + k_s * I * pow(max(dot(n, h), 0.0), p);

    // New in Recitation 09 (given): the water reflects the sky. reflect() mirrors the direction from the
    // camera about the normal, and the cube map gives the sky in that direction. The Fresnel factor
    // (Schlick) makes the reflection weak when you look straight down and strong at a grazing angle.
    vec3 mirrored = texture(sky, reflect(-v, n)).rgb;
    float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    c = mix(c, mirrored, fresnel);
    c = mix(c, texture(sky, fragPos - viewPos).rgb, 1.0 - exp(-HAZE * length(fragPos - viewPos)));

    // The edge of the world (given): the water fades out near the border of the grid, as the ground does.
    // It is also more opaque where it reflects more.
    float alpha = mix(WATER_ALPHA, 1.0, fresnel) * (1.0 - smoothstep(3.55, 3.98, length(fragPos.xy)));
    color = vec4(c, alpha);
}
