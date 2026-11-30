#pragma once
#include <string>
#include <vector>
#include "Helpers/ShaderHelper.h"
#include "Helpers/GlError.h"
#include "Helpers/Matrices.h"
#include "Texture.h"

/// The sky: a cube map, drawn on a cube around the camera.
/// Task 1a is in init() below. Tasks 1b and 1c are in Shaders/sky_vshader.glsl.
///
/// The six images are in Textures/. They were computed for our Z-up world (see tools/make_sky.py),
/// so the shaders read the cube map with the world direction as it is.

/// The six faces, in the order of the OpenGL enums GL_TEXTURE_CUBE_MAP_POSITIVE_X + i:
/// +x, -x, +y, -y, +z (up), -z (down).
const char* const SKY_FACES[6] = {
    "Textures/sky_px.png", "Textures/sky_nx.png",
    "Textures/sky_py.png", "Textures/sky_ny.png",
    "Textures/sky_pz.png", "Textures/sky_nz.png" };

/// A cube from -1 to 1 (given). Its corners are also the directions the sky is read in.
///        7--------6
///       /|       /|        z
///      4--------5 |        |  y
///      | |      | |        | /
///      | 3------|-2        |/
///      |/       |/         o----- x
///      0--------1
const float SKY_CUBE_VERTICES[8 * 3] = {
    -1, -1, -1,   1, -1, -1,   1, 1, -1,   -1, 1, -1,
    -1, -1,  1,   1, -1,  1,   1, 1,  1,   -1, 1,  1 };
const unsigned int SKY_CUBE_INDICES[36] = {
    0, 1, 5,  5, 4, 0,    // y = -1
    1, 2, 6,  6, 5, 1,    // x = +1
    2, 3, 7,  7, 6, 2,    // y = +1
    3, 0, 4,  4, 7, 3,    // x = -1
    4, 5, 6,  6, 7, 4,    // z = +1, the top
    3, 2, 1,  1, 0, 3 };  // z = -1, the bottom

class Sky {
public:
    GLuint pid = 0, cubeMap = 0;
    GLuint vao = 0, vbo = 0, ebo = 0;
    ShaderHelper shader;

    void init() {
        pid = shader.load_shaders("Shaders/sky_vshader.glsl", "Shaders/sky_fshader.glsl");
        if (!pid) exit(EXIT_FAILURE);

        // The cube map: one texture with six square images.
        glGenTextures(1, &cubeMap);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
        ///TODO Task 1a: Upload the six faces. For i = 0 to 5:
        //   1. read the image SKY_FACES[i] with readPNG() from Texture.h (it gives the bytes, the width and the height);
        //   2. upload it with glTexImage2D, as for a 2D texture, but with the target
        //      GL_TEXTURE_CUBE_MAP_POSITIVE_X + i instead of GL_TEXTURE_2D, the internal format GL_RGBA8,
        //      and the format GL_RGBA, GL_UNSIGNED_BYTE.
        // The six targets are numbered one after the other, in the order of SKY_FACES.
        // Until then, the cube map has no images, and every read from it gives black.
        // A direction never leaves the cube, so CLAMP_TO_EDGE. SEAMLESS blends across the edges of the faces.
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        // The cube (given)
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(SKY_CUBE_VERTICES), SKY_CUBE_VERTICES, GL_STATIC_DRAW);
        GLint pos = glGetAttribLocation(pid, "vposition");
        glEnableVertexAttribArray(pos);
        glVertexAttribPointer(pos, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(SKY_CUBE_INDICES), SKY_CUBE_INDICES, GL_STATIC_DRAW);
        glBindVertexArray(0);
        check_error_gl();
    }

    /// Lets another shader program read the sky (the terrain, the water and the trees fade into it).
    void bind(GLuint program, const char* name, int unit) const {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
        glUniform1i(glGetUniformLocation(program, name), unit);
    }

    /// Draws the sky (given). Call it after everything opaque, so it only fills the pixels that nothing
    /// covered, and before the see-through water, so the water can blend with it.
    void draw(const Mat4x4& V, const Mat4x4& P) {
        glUseProgram(pid);
        setUniform(pid, "V", V);
        setUniform(pid, "P", P);
        bind(pid, "sky", 0);
        // After Task 1c the sky has depth 1, the value the depth buffer is cleared to.
        // GL_LEQUAL lets it pass there; the default GL_LESS would not.
        glDepthFunc(GL_LEQUAL);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
        glDepthFunc(GL_LESS);
        glUseProgram(0);
    }

    void cleanup() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteVertexArrays(1, &vao);
        glDeleteTextures(1, &cubeMap);
        glDeleteProgram(pid);
    }
};
