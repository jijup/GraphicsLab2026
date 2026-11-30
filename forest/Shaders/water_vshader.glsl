#version 330 core
in vec3 vposition;

uniform mat4 V;
uniform mat4 P;
uniform float seaLevel;
uniform float time;       ///< seconds since the start

out vec3 fragPos;         ///< world position
out vec3 waveNormal;      ///< normal of the wave surface (Recitation 08, Task 4)
out vec2 uv;              ///< texture coordinates (Recitation 08, Task 3)

const float WATER_TILE = 2.0;   ///< world size of one copy of the water textures

///--- Waves (Recitation 08, Task 4): direction D, wavelength, amplitude A and speed of each wave
const int NUM_WAVES = 4;
const vec2 DIR[NUM_WAVES] = vec2[](vec2(1.0, 0.35), vec2(0.6, 1.0), vec2(-0.7, 0.8), vec2(1.0, -0.6));
const float WAVELENGTH[NUM_WAVES] = float[](1.7, 1.1, 0.75, 0.5);
const float AMPLITUDE[NUM_WAVES] = float[](0.030, 0.018, 0.010, 0.006);
const float SPEED[NUM_WAVES] = float[](0.45, 0.36, 0.30, 0.24);

void main() {
    vec2 xy = vposition.xy;
    float z = seaLevel;
    vec3 n = vec3(0.0, 0.0, 1.0);   // flat water

    {   // the waves of Recitation 08
        float dzdx = 0.0, dzdy = 0.0;
        for (int i = 0; i < NUM_WAVES; ++i) {
            vec2 D = normalize(DIR[i]);
            float k = 2.0 * 3.14159265 / WAVELENGTH[i];   // wave number
            float w = SPEED[i] * k;                        // angular frequency
            float phase = k * dot(D, xy) - w * time;
            z += AMPLITUDE[i] * sin(phase);
            dzdx += AMPLITUDE[i] * k * D.x * cos(phase);
            dzdy += AMPLITUDE[i] * k * D.y * cos(phase);
        }
        n = normalize(vec3(-dzdx, -dzdy, 1.0));
    }

    uv = xy / WATER_TILE;
    waveNormal = n;
    fragPos = vec3(xy, z);
    gl_Position = P * V * vec4(fragPos, 1.0);
}
