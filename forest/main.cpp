#include <cmath>
#include <cstdio>
#include <algorithm>
#include "Helpers/ShaderHelper.h"
#include "Helpers/GlError.h"
#include "Helpers/Matrices.h"
#include "Helpers/Capture.h"
#include "Terrain.h"
#include "Water.h"
#include "Sky.h"
#include "FlyCamera.h"
#include "Forest.h"

/// Recitation 09: a sky, a camera you can fly, and a forest of L-system trees,
/// on the island of Recitation 08.
///   Task 1: Sky.h and Shaders/sky_vshader.glsl
///   Task 2: FlyCamera.h
///   Task 3: LSystem.h
///
/// Keys and mouse:
///   W, A, S, D    fly forward, left, back, right (Task 2)
///   left drag     look around (Task 2)
///   1, 2, 3       Perlin noise, fBm, ridged multifractal (the trees are planted again)
///   UP, DOWN      more or fewer octaves
///   N             a new forest: plant the trees at new random spots
///   F             wireframe
///   P             save a screenshot (screenshot_000.png, ...)

const int WINDOW_WIDTH = 800, WINDOW_HEIGHT = 800;
const float FOV = 60.0f;   ///< vertical field of view, in degrees

Terrain terrain;
Water water;
Sky sky;
Forest forest;
FlyCamera camera;
NoiseSettings noise;
Light light;
bool wireframe = false;

///--- Mouse: while the left button is held, every motion of the mouse turns the camera
bool dragging = false;
double lastX = 0.0, lastY = 0.0;

void mouseButtonCallback(GLFWwindow* window, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    dragging = (action == GLFW_PRESS);
    glfwGetCursorPos(window, &lastX, &lastY);
}

void cursorPosCallback(GLFWwindow*, double x, double y) {
    if (dragging) camera.turn(float(x - lastX), float(y - lastY));
    lastX = x;
    lastY = y;
}

void keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
    bool replant = false;
    if (key == GLFW_KEY_1) { noise.mode = 1; replant = true; }
    if (key == GLFW_KEY_2) { noise.mode = 2; replant = true; }
    if (key == GLFW_KEY_3) { noise.mode = 3; replant = true; }
    if (key == GLFW_KEY_UP)   { noise.octaves = std::min(10, noise.octaves + 1); replant = true; }
    if (key == GLFW_KEY_DOWN) { noise.octaves = std::max(1, noise.octaves - 1); replant = true; }
    if (key == GLFW_KEY_N) { forest.seed++; replant = true; }
    if (key == GLFW_KEY_F) wireframe = !wireframe;
    if (key == GLFW_KEY_P) {
        static int count = 0;
        char name[32];
        snprintf(name, sizeof(name), "screenshot_%03d.png", count++);
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        saveScreenshot(name, w, h);
    }
    if (replant) {
        forest.plant(noise);
        const char* names[] = { "", "Perlin", "fBm", "ridged" };
        printf("%s noise, %d octaves, forest %u\n", names[noise.mode], noise.octaves, forest.seed);
    }
}

void display(int width, int height, float time) {
    glViewport(0, 0, width, height);
    glClearColor(0.42f, 0.42f, 0.45f, 1.0f);   // grey: wherever you see it, the sky is missing
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Vec3 eye = camera.position;
    Mat4x4 V = camera.view();
    Mat4x4 P = perspective(FOV, width / float(height), 0.01f, 50.0f);

    glEnable(GL_DEPTH_TEST);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    terrain.draw(V, P, eye, noise, light, sky);
    forest.draw(V, P, eye, light, sky);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    sky.draw(V, P);                            // after everything opaque: only the pixels nothing covered
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    water.draw(V, P, eye, light, time, sky);   // last, because it is see-through: it blends with the sky too
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    check_error_gl();
}

int main(int argc, char** argv) {
    CaptureOptions capture;   // --shot file.png saves one frame and quits (used for the wiki figures)
    capture.parse(argc, argv);
    wireframe = capture.wire;

    glewExperimental = true;
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);   // needed on macOS
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Recitation 09: Forest", NULL, NULL);
    if (window == NULL) {
        fprintf(stderr, "Failed to open GLFW window. Your GPU or driver may not support OpenGL 3.3.\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return -1;
    }
    glGetError();   // GLEW can leave a harmless error behind
    glfwSwapInterval(1);   // one frame per screen refresh, usually 60 per second
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);

    sky.init();
    terrain.init();
    water.init();
    forest.init(noise);

    if (capture.camera) {   // a different view, for the figures of the wiki
        camera.position = Vec3(capture.eye[0], capture.eye[1], capture.eye[2]);
        camera.lookTowards(Vec3(capture.target[0], capture.target[1], capture.target[2]));
    }

    double startTime = glfwGetTime();
    int frame = 0;
    while (!glfwWindowShouldClose(window)) {
        // Seconds since the start. When recording frames, the time steps by exactly capture.dt per frame.
        float time = capture.shot.empty() ? float(glfwGetTime() - startTime) : frame * capture.dt;

        // The camera moves a fixed step per frame. So it flies faster on a faster computer;
        // Assignment 2 fixes that by scaling the step with the time between two frames.
        camera.move(window);
        if (capture.has("--fly")) {   // a flight along a straight line, for the animation of the wiki
            float s = frame / float(std::max(1, capture.frames - 1));
            camera.position = Vec3(2.8f - 3.6f * s, -2.9f + 1.3f * s, 0.80f + 0.05f * std::sin(3.14159265f * s));
            camera.yaw = 2.55f - 0.6f * s;
            camera.pitch = -0.12f;
        }

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        display(width, height, time);

        if (!capture.shot.empty()) {
            saveScreenshot(capture.frameName(frame), width, height);
            if (frame + 1 >= capture.frames) glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        ++frame;
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    forest.cleanup();
    water.cleanup();
    terrain.cleanup();
    sky.cleanup();
    glfwTerminate();
    return EXIT_SUCCESS;
}
