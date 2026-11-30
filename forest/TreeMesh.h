#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include "Helpers/ShaderHelper.h"
#include "Helpers/GlError.h"

/// The mesh of one tree (given): every branch is a copy of a unit cylinder and every leaf cluster
/// a copy of a small, rough ball, each moved into place by its matrix from the turtle.
/// All the copies are merged into one vertex buffer, so a whole tree is one draw call.
/// Nothing to do here.

struct TreeVertex {
    float position[3];
    float normal[3];
    float color[3];
};

const int CYLINDER_SIDES = 7;      ///< a branch is a 7 sided prism: enough for thin branches
const float CYLINDER_TOP = 0.85f;  ///< radius of the top of a branch: it tapers a little

class TreeMesh {
public:
    std::vector<TreeVertex> vertices;
    std::vector<unsigned int> indices;

    /// Adds one vertex, moved by the matrix M. A normal is moved by the inverse transpose of M
    /// (Transformations lecture), because the branches are scaled differently along x, y and z.
    void addVertex(const Mat4x4& M, const Vec3& p, const Vec3& n, const Vec3& c) {
        Vec3 q = (M * p.homogeneous()).head<3>();
        Eigen::Matrix3f N = M.topLeftCorner<3, 3>().inverse().transpose();
        Vec3 m = (N * n).normalized();
        vertices.push_back({ { q.x(), q.y(), q.z() }, { m.x(), m.y(), m.z() }, { c.x(), c.y(), c.z() } });
    }

    /// A unit cylinder: radius 1 at z = 0, radius CYLINDER_TOP at z = 1, open at both ends.
    void addBranch(const Mat4x4& M, const Vec3& bark) {
        unsigned int base = unsigned(vertices.size());
        for (int i = 0; i <= CYLINDER_SIDES; ++i) {
            float t = 2.0f * 3.14159265f * i / CYLINDER_SIDES;
            Vec3 n(std::cos(t), std::sin(t), 0.0f);
            addVertex(M, Vec3(n.x(), n.y(), 0.0f), n, bark);
            addVertex(M, Vec3(CYLINDER_TOP * n.x(), CYLINDER_TOP * n.y(), 1.0f), n, bark * 1.08f);
        }
        for (int i = 0; i < CYLINDER_SIDES; ++i) {
            unsigned int a = base + 2 * i, b = a + 1, c = a + 2, d = a + 3;
            indices.insert(indices.end(), { a, c, d, a, d, b });
        }
    }

    /// A leaf cluster: an icosahedron with its corners pushed in and out a little, flat shaded.
    /// "seed" makes every cluster a little different in shape and colour.
    void addLeaves(const Mat4x4& M, const Vec3& leaf, unsigned int seed) {
        const float g = 1.618034f;
        Vec3 p[12] = { {-1, g, 0}, {1, g, 0}, {-1, -g, 0}, {1, -g, 0}, {0, -1, g}, {0, 1, g},
                       {0, -1, -g}, {0, 1, -g}, {g, 0, -1}, {g, 0, 1}, {-g, 0, -1}, {-g, 0, 1} };
        const int f[20][3] = { {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},
                               {3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1} };
        for (int i = 0; i < 12; ++i) {
            seed = seed * 1664525u + 1013904223u;
            p[i] = p[i].normalized() * (0.75f + 0.5f * float(seed >> 8) / 16777216.0f);
        }
        seed = seed * 1664525u + 1013904223u;
        Vec3 c = leaf * (0.8f + 0.4f * float(seed >> 8) / 16777216.0f);
        for (int k = 0; k < 20; ++k) {
            Vec3 a = p[f[k][0]], b = p[f[k][1]], d = p[f[k][2]];
            Vec3 n = (b - a).cross(d - a).normalized();
            unsigned int base = unsigned(vertices.size());
            addVertex(M, a, n, c);
            addVertex(M, b, n, c);
            addVertex(M, d, n, c);
            indices.insert(indices.end(), { base, base + 1, base + 2 });
        }
    }

    void build(const std::vector<Mat4x4>& branches, const std::vector<Mat4x4>& leaves,
               const Vec3& bark, const Vec3& leaf) {
        vertices.clear();
        indices.clear();
        for (const Mat4x4& M : branches) addBranch(M, bark);
        for (size_t i = 0; i < leaves.size(); ++i) addLeaves(leaves[i], leaf, unsigned(i) * 2654435761u + 7u);
    }

    /// The height of the tree: the highest vertex.
    float height() const {
        float h = 0.0f;
        for (const TreeVertex& v : vertices) h = std::max(h, v.position[2]);
        return h;
    }
};
