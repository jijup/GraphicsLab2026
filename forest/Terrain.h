#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "Helpers/ShaderHelper.h"
#include "Helpers/GlError.h"
#include "Helpers/Matrices.h"
#include "Grid.h"
#include "Texture.h"
#include "Sky.h"

///--- Grid and scene settings
const int   GRID_CELLS = 256;    ///< cells per side, so (GRID_CELLS + 1)^2 vertices
const float GRID_SIZE = 8.0f;    ///< the grid covers [-4, 4] x [-4, 4]
const float SEA_LEVEL = 0.0f;    ///< height of the water surface

///--- Noise settings, changed with the keys in main.cpp (the same as in Recitation 07)
struct NoiseSettings {
    int mode = 3;                ///< 1 Perlin, 2 fBm, 3 ridged multifractal
    int octaves = 5;             ///< K
    float H = 1.0f;              ///< roughness: larger is smoother
    float lacunarity = 2.0f;     ///< L: frequency gain per octave
    float baseFrequency = 0.5f;  ///< noise cells per world unit at octave 0
    float heightScale = 0.8f;    ///< world height of a noise value of 1
};

///--- The height of the terrain on the CPU (given). The same functions as in Shaders/terrain_vshader.glsl,
/// in C++, so the program knows where the ground is when it plants the trees (Forest.h).
namespace cpu {
inline uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
inline Vec2 gradient(int cx, int cy) {
    uint32_t h = hash(uint32_t(cx) * 1597334677u ^ hash(uint32_t(cy) * 3812015801u));
    float angle = float(h) * (6.2831853f / 4294967296.0f);
    return Vec2(std::cos(angle), std::sin(angle));
}
inline float fade(float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float perlin(Vec2 p) {
    int x0 = int(std::floor(p.x())), y0 = int(std::floor(p.y()));
    Vec2 d(p.x() - std::floor(p.x()), p.y() - std::floor(p.y()));
    float s = gradient(x0, y0).dot(d);
    float t = gradient(x0 + 1, y0).dot(d - Vec2(1, 0));
    float u = gradient(x0, y0 + 1).dot(d - Vec2(0, 1));
    float v = gradient(x0 + 1, y0 + 1).dot(d - Vec2(1, 1));
    return mix(mix(s, t, fade(d.x())), mix(u, v, fade(d.x())), fade(d.y()));
}
inline float noise(Vec2 p, const NoiseSettings& n) {
    float result = 0.0f, weight = 1.0f, frequency = 1.0f;
    for (int k = 0; k < n.octaves; ++k) {
        float a = std::pow(n.lacunarity, -float(k) * n.H);
        if (n.mode == 1) return perlin(p);
        if (n.mode == 2) { result += a * perlin(frequency * p); }
        else {
            float signal = 1.0f - std::fabs(perlin(frequency * p));
            signal *= signal;
            signal *= weight;
            result += signal * a;
            weight = std::min(1.0f, std::max(0.0f, signal * 2.0f));
        }
        frequency *= n.lacunarity;
    }
    return n.mode == 2 ? result : result * 0.8f - 1.0f;
}
inline float smoothstep(float a, float b, float x) {
    float t = std::min(1.0f, std::max(0.0f, (x - a) / (b - a)));
    return t * t * (3.0f - 2.0f * t);
}
inline float terrainHeight(Vec2 xy, const NoiseSettings& n) {
    float s = 1.0f - smoothstep(0.3f, 1.0f, xy.norm() / 4.0f);
    return n.heightScale * (noise(xy * n.baseFrequency, n) + 0.9f) * s - 0.6f * (1.0f - s) - 0.15f;
}
}

///--- The sun: a directional light, in the notation of the lectures and Assignment 1
struct Light {
    Vec3 sunDir = Vec3(-0.78f, 0.50f, 0.42f).normalized();   ///< direction TO the sun: low, in the west
    Vec3 I = Vec3(1.00f, 0.84f, 0.64f);                      ///< I: sunlight, warm
    Vec3 I_a = Vec3(0.32f, 0.36f, 0.46f);                    ///< I_a: ambient light from the sky, cool
};

/// Sets the light uniforms of a shader program. The terrain and the water both use them.
inline void setLight(GLuint pid, const Light& light, const Vec3& cameraPos) {
    setUniform(pid, "sunDir", light.sunDir);
    setUniform(pid, "I", light.I);
    setUniform(pid, "I_a", light.I_a);
    setUniform(pid, "viewPos", cameraPos);
}

class Terrain {
public:
    GLuint pid = 0;
    Grid grid;
    GLuint sand = 0, grass = 0, rock = 0, snow = 0;
    ShaderHelper shader;

    void init() {
        pid = shader.load_shaders("Shaders/terrain_vshader.glsl", "Shaders/terrain_fshader.glsl");
        if (!pid) exit(EXIT_FAILURE);
        grid.init(pid, GRID_CELLS, GRID_SIZE);
        sand = loadTexture("Textures/sand.png");
        grass = loadTexture("Textures/grass.png");
        rock = loadTexture("Textures/rock.png");
        snow = loadTexture("Textures/snow.png");
        check_error_gl();
    }

    void draw(const Mat4x4& V, const Mat4x4& P, const Vec3& cameraPos, const NoiseSettings& n, const Light& light, const Sky& sky) {
        glUseProgram(pid);
        setUniform(pid, "V", V);
        setUniform(pid, "P", P);
        setLight(pid, light, cameraPos);
        setUniform(pid, "mode", n.mode);
        setUniform(pid, "octaves", n.octaves);
        setUniform(pid, "H", n.H);
        setUniform(pid, "lacunarity", n.lacunarity);
        setUniform(pid, "baseFrequency", n.baseFrequency);
        setUniform(pid, "heightScale", n.heightScale);
        setUniform(pid, "gridStep", GRID_SIZE / GRID_CELLS);   // distance between two neighbouring vertices
        setUniform(pid, "seaLevel", SEA_LEVEL);
        bindTexture(pid, "sandTex", sand, 0);
        bindTexture(pid, "grassTex", grass, 1);
        bindTexture(pid, "rockTex", rock, 2);
        bindTexture(pid, "snowTex", snow, 3);
        sky.bind(pid, "sky", 4);
        grid.draw();
        glUseProgram(0);
    }

    void cleanup() {
        grid.cleanup();
        GLuint t[] = { sand, grass, rock, snow };
        glDeleteTextures(4, t);
        glDeleteProgram(pid);
    }
};
