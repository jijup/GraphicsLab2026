#pragma once
#include <cmath>
#include <algorithm>
#include "Helpers/ShaderHelper.h"
#include "Helpers/Matrices.h"

/// A camera you fly with: W, A, S, D move it, and dragging with the left mouse button turns it.
/// Task 2 is in this file. The world is Z-up, as in Recitations 07 and 08.
///
/// The camera stores where it is and two angles, as in the Viewing lecture:
///   yaw:   the angle around the z axis, from the x axis, counterclockwise seen from above;
///   pitch: the angle above the ground (negative: looking down).

const float PI = 3.14159265f;

///--- The start: over the sea, south east of the island, looking at the island and the evening sun
const Vec3 START_POSITION = Vec3(2.90f, -3.00f, 0.60f);
const float START_YAW = 2.34f;       ///< radians, about 134 degrees: toward the north west
const float START_PITCH = -0.03f;    ///< radians: a little down

///--- Settings
const float STEP = 0.015f;           ///< distance moved per frame while a key is held
const float TURN = 0.004f;           ///< radians per pixel of mouse motion
const float PITCH_LIMIT = 1.55f;     ///< radians, about 89 degrees

class FlyCamera {
public:
    Vec3 position = START_POSITION;
    float yaw = START_YAW;
    float pitch = START_PITCH;
    const Vec3 up = Vec3(0.0f, 0.0f, 1.0f);   ///< the world's up

    /// The unit vector the camera looks along.
    Vec3 front() const {
        ///TODO Task 2a: The view direction from yaw and pitch, in our Z-up world:
        //   x = cos(pitch) cos(yaw),   y = cos(pitch) sin(yaw),   z = sin(pitch)
        // It has length 1. Until then, the camera looks in the start direction.
        return Vec3(-0.6953f, 0.7181f, -0.0300f);
    }

    /// The unit vector to the right of the camera. It is horizontal.
    Vec3 right() const {
        ///TODO Task 2a: The right vector is perpendicular to front() and to up: their cross product.
        // Which order gives the right, and not the left? Normalize it: front() and up are not perpendicular.
        return Vec3(0.7185f, 0.6956f, 0.0f);
    }

    /// Called once per frame (from main.cpp): moves the camera while W, A, S or D is held.
    void move(GLFWwindow* window) {
        ///TODO Task 2b: Move by STEP along front() for W, back for S, along right() for D and back for A.
        // glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS is true while W is held.
        // Use four separate if statements, so two keys can be held at once (W and D: forward and to the right).
        (void)window;
    }

    /// Called by main.cpp while the left mouse button is held: the mouse moved dx pixels right and dy pixels down.
    void turn(float dx, float dy) {
        ///TODO Task 2c: Turn the camera the way the mouse moves.
        //   Mouse to the right: turn right, so the yaw goes down by TURN * dx.
        //   Mouse up (dy < 0):  look up, so the pitch goes up by TURN * (-dy).
        // Then clamp the pitch to [-PITCH_LIMIT, PITCH_LIMIT], so the camera never looks straight up or down.
        (void)dx; (void)dy;
    }

    /// The view matrix (given): the camera at position, looking at the point one unit along front().
    Mat4x4 view() const {
        return lookAt(position, position + front(), up);
    }

    /// Points the camera at a target (used only to make the figures of the wiki).
    void lookTowards(const Vec3& target) {
        Vec3 d = (target - position).normalized();
        yaw = std::atan2(d.y(), d.x());
        pitch = std::asin(d.z());
    }
};
