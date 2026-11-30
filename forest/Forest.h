#pragma once
#include <cstddef>
#include <cstdio>
#include <random>
#include <vector>
#include "Terrain.h"
#include "Sky.h"
#include "LSystem.h"
#include "TreeMesh.h"

/// The forest (given): two kinds of tree, grown with your L-system code, planted at random
/// spots on the island and drawn with instancing. Nothing to do here.
///
/// Instancing: the GPU draws the same mesh many times in one call, glDrawElementsInstanced.
/// Each copy, or instance, reads its own values from a second buffer (where the tree stands,
/// its size, its angle). glVertexAttribDivisor(location, 1) says: this attribute changes once
/// per instance, not once per vertex.

///--- The two kinds of tree
struct Species {
    const char* name;
    LSystem ls;
    Vec3 bark, leaf;
    int count;           ///< how many trees of this kind
    float height;        ///< average height in the world
};

const Species SPECIES[2] = {
    { "broadleaf",
      { "FFX", { { 'X', "[&FX]/[&FX]/[&FX]" } },
        4, 32.0f, 137.5f, 1.0f, 0.10f, 0.82f, 0.62f, 0.62f },
      Vec3(0.30f, 0.22f, 0.16f), Vec3(0.30f, 0.50f, 0.13f), 150, 0.20f },
    { "conifer",
      { "FA", { { 'A', "F[&&&B]/[&&&B]/[&&&B]/[&&&B]/A" }, { 'B', "F[-F][+F]B" } },
        6, 24.0f, 100.0f, 1.0f, 0.10f, 0.55f, 0.45f, 0.42f },
      Vec3(0.28f, 0.20f, 0.15f), Vec3(0.10f, 0.28f, 0.14f), 130, 0.26f },
};

///--- Where trees may grow: on land, within this distance of the middle
const float FOREST_RADIUS = 3.0f;
const float MIN_HEIGHT = 0.05f;   ///< just above the sea

struct Instance {
    float place[4];   ///< x, y, z of the foot of the tree, and its scale
    float vary[2];    ///< angle around z, and a brightness factor
};

class Forest {
public:
    GLuint pid = 0;
    ShaderHelper shader;
    struct Kind {
        GLuint vao = 0, vbo = 0, ebo = 0, ibo = 0;
        GLsizei numIndices = 0, numInstances = 0;
        float modelHeight = 1.0f;
    } kinds[2];
    unsigned int seed = 2026;

    void init(const NoiseSettings& noise) {
        pid = shader.load_shaders("Shaders/tree_vshader.glsl", "Shaders/tree_fshader.glsl");
        if (!pid) exit(EXIT_FAILURE);
        for (int k = 0; k < 2; ++k) grow(k);
        plant(noise);
    }

    /// Grows one kind of tree with your rewrite() and turtle(), and uploads its mesh.
    void grow(int k) {
        const Species& sp = SPECIES[k];
        std::string s = rewrite(sp.ls);
        std::vector<Mat4x4> branches, leaves;
        turtle(s, sp.ls, branches, leaves);
        TreeMesh mesh;
        mesh.build(branches, leaves, sp.bark, sp.leaf);
        printf("%s: %d symbols, %d branches, %d leaf clusters\n", sp.name, int(s.size()),
               int(branches.size()), int(leaves.size()));

        Kind& kd = kinds[k];
        kd.numIndices = GLsizei(mesh.indices.size());
        kd.modelHeight = std::max(mesh.height(), 1e-3f);
        glGenVertexArrays(1, &kd.vao);
        glBindVertexArray(kd.vao);
        glGenBuffers(1, &kd.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, kd.vbo);
        glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(TreeVertex), mesh.vertices.data(), GL_STATIC_DRAW);
        attribute("vposition", 3, sizeof(TreeVertex), offsetof(TreeVertex, position), 0);
        attribute("vnormal", 3, sizeof(TreeVertex), offsetof(TreeVertex, normal), 0);
        attribute("vcolor", 3, sizeof(TreeVertex), offsetof(TreeVertex, color), 0);
        glGenBuffers(1, &kd.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, kd.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(unsigned int), mesh.indices.data(), GL_STATIC_DRAW);
        // The per instance buffer. It is filled by plant().
        glGenBuffers(1, &kd.ibo);
        glBindBuffer(GL_ARRAY_BUFFER, kd.ibo);
        attribute("place", 4, sizeof(Instance), offsetof(Instance, place), 1);
        attribute("vary", 2, sizeof(Instance), offsetof(Instance, vary), 1);
        glBindVertexArray(0);
        check_error_gl();
    }

    /// Plants the trees at random spots on the island: a random point in the disc, kept if it is on land.
    /// Call it again after the terrain changes (keys 1, 2, 3, Up, Down) or with a new seed (key N).
    void plant(const NoiseSettings& noise) {
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> U(0.0f, 1.0f);
        for (int k = 0; k < 2; ++k) {
            std::vector<Instance> trees;
            for (int tries = 0; tries < 100 * SPECIES[k].count && int(trees.size()) < SPECIES[k].count; ++tries) {
                float r = FOREST_RADIUS * std::sqrt(U(rng)), t = 2.0f * 3.14159265f * U(rng);
                Vec2 xy(r * std::cos(t), r * std::sin(t));
                float z = cpu::terrainHeight(xy, noise);
                if (z < MIN_HEIGHT) continue;
                float size = SPECIES[k].height * (0.7f + 0.6f * U(rng)) / kinds[k].modelHeight;
                trees.push_back({ { xy.x(), xy.y(), z - 0.01f, size }, { 2.0f * 3.14159265f * U(rng), 0.8f + 0.4f * U(rng) } });
            }
            kinds[k].numInstances = GLsizei(trees.size());
            glBindBuffer(GL_ARRAY_BUFFER, kinds[k].ibo);
            glBufferData(GL_ARRAY_BUFFER, trees.size() * sizeof(Instance), trees.data(), GL_STATIC_DRAW);
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void draw(const Mat4x4& V, const Mat4x4& P, const Vec3& cameraPos, const Light& light, const Sky& sky) {
        glUseProgram(pid);
        setUniform(pid, "V", V);
        setUniform(pid, "P", P);
        setLight(pid, light, cameraPos);
        sky.bind(pid, "sky", 0);
        for (const Kind& kd : kinds) {
            if (kd.numIndices == 0 || kd.numInstances == 0) continue;   // no tree yet (before Task 3)
            glBindVertexArray(kd.vao);
            glDrawElementsInstanced(GL_TRIANGLES, kd.numIndices, GL_UNSIGNED_INT, 0, kd.numInstances);
        }
        glBindVertexArray(0);
        glUseProgram(0);
    }

    void cleanup() {
        for (Kind& kd : kinds) {
            GLuint b[] = { kd.vbo, kd.ebo, kd.ibo };
            glDeleteBuffers(3, b);
            glDeleteVertexArrays(1, &kd.vao);
        }
        glDeleteProgram(pid);
    }

private:
    /// Describes one attribute of the bound buffer. divisor 0: per vertex, 1: per instance.
    void attribute(const char* name, int size, int stride, size_t offset, int divisor) {
        GLint loc = glGetAttribLocation(pid, name);
        if (loc < 0) return;
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, size, GL_FLOAT, GL_FALSE, stride, (void*)offset);
        glVertexAttribDivisor(loc, divisor);
    }
};
