#version 330 core
in vec3 fragPos;
in vec3 normal;
in vec3 albedo;

uniform vec3 sunDir;
uniform vec3 I;
uniform vec3 I_a;
uniform vec3 viewPos;
uniform samplerCube sky;

out vec4 color;

const vec3 k_s = vec3(0.04);   ///< bark and leaves are hardly shiny
const float p = 12.0;
const float HAZE = 0.035;      ///< the same haze as the terrain

void main() {
    vec3 n = normalize(normal);
    vec3 l = normalize(sunDir);
    vec3 v = normalize(viewPos - fragPos);
    if (dot(n, v) < 0.0) n = -n;   // the inside of a branch tip: light it as the outside
    vec3 h = normalize(l + v);
    vec3 c = albedo * I_a + albedo * I * max(dot(n, l), 0.0) + k_s * I * pow(max(dot(n, h), 0.0), p);

    // Haze: far away, the colour fades toward the sky behind it
    float d = length(fragPos - viewPos);
    c = mix(c, texture(sky, fragPos - viewPos).rgb, 1.0 - exp(-HAZE * d));
    color = vec4(c, 1.0);
}
