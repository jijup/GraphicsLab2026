#version 330 core
in vec3 fragPos;    ///< world position
in vec3 normal;     ///< world normal, interpolated from the vertices

uniform vec3 sunDir;      ///< direction to the sun (unit length)
uniform vec3 I;           ///< sunlight
uniform vec3 I_a;         ///< ambient light
uniform vec3 viewPos;     ///< camera position
uniform float seaLevel;
uniform sampler2D sandTex;
uniform sampler2D grassTex;
uniform sampler2D rockTex;
uniform sampler2D snowTex;
uniform samplerCube sky;    ///< the sky of Task 1 (black until then)

out vec4 color;

///--- Material of the terrain. k_a and k_d are the colour of the ground (Recitation 08, Task 2).
const vec3 k_s = vec3(0.10);   ///< specular colour: the ground is not shiny
const float p = 16.0;          ///< specular exponent

///--- Texturing levels (world heights; the sea is at 0)
const float SAND_TOP = 0.10;   ///< sand below, grass above
const float GRASS_TOP = 0.52;  ///< grass below, rock above
const float SNOW_LINE = 0.80;  ///< rock below, snow above
const float BLEND = 0.05;      ///< half width of the blend between two layers
const float TEX_REPEAT = 1.5;  ///< texture repeats per world unit

///--- The round edge of the world, and the haze
const float EDGE_START = 3.55, EDGE_END = 3.98;
const float HAZE = 0.035;      ///< how fast far things fade into the sky

///--- Blinn-Phong: ambient + diffuse + specular, for the directional light of the sun.
vec3 blinnPhong(vec3 n, vec3 k_a, vec3 k_d) {
    vec3 l = normalize(sunDir);
    vec3 v = normalize(viewPos - fragPos);
    vec3 h = normalize(l + v);
    vec3 ambient = k_a * I_a;
    vec3 diffuse = k_d * I * max(dot(n, l), 0.0);
    vec3 specular = k_s * I * pow(max(dot(n, h), 0.0), p);
    return ambient + diffuse + specular;
}

///--- The colour of the ground at height h. uv are the texture coordinates.
vec3 terrainColor(float h, vec2 uv) {
    vec3 sand = texture(sandTex, uv).rgb;
    vec3 grass = texture(grassTex, uv).rgb;
    vec3 rock = texture(rockTex, uv).rgb;
    vec3 snow = texture(snowTex, uv).rgb;
    vec3 c = sand;
    c = mix(c, grass, smoothstep(SAND_TOP - BLEND, SAND_TOP + BLEND, h));
    c = mix(c, rock, smoothstep(GRASS_TOP - BLEND, GRASS_TOP + BLEND, h));
    c = mix(c, snow, smoothstep(SNOW_LINE - BLEND, SNOW_LINE + BLEND, h));
    return c;
}

void main() {
    vec3 n = normalize(normal);   // interpolation makes the normal a little shorter than 1
    vec3 ground = terrainColor(fragPos.z, fragPos.xy * TEX_REPEAT);
    vec3 c = blinnPhong(n, ground, ground);

    // Under the sea (given): the light gets bluer and dimmer with depth.
    float depth = seaLevel - fragPos.z;
    if (depth > 0.0)
        c = mix(c * vec3(0.55, 0.80, 0.85), vec3(0.02, 0.10, 0.18), smoothstep(0.0, 0.45, depth));

    // New in Recitation 09 (given): the sky behind this point, read in the direction from the camera.
    // Far things fade a little into it (haze), and the edge of the world fades into it completely,
    // so the island seems to sit in the open sea of the sky.
    vec3 behind = texture(sky, fragPos - viewPos).rgb;
    c = mix(c, behind, 1.0 - exp(-HAZE * length(fragPos - viewPos)));
    c = mix(c, behind, smoothstep(EDGE_START, EDGE_END, length(fragPos.xy)));

    color = vec4(c, 1.0);
}
