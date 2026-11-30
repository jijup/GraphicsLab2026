#version 330 core
in vec3 vposition;     ///< a corner of the cube from -1 to 1

uniform mat4 V;
uniform mat4 P;

out vec3 dir;          ///< the direction to read the sky in

void main() {
    // The direction from the middle of the cube to this corner. The GPU interpolates it,
    // so every pixel of the cube gets the direction from the camera through that pixel.
    dir = vposition;

    ///TODO Task 1b: The sky is infinitely far away, so it must not move when the camera moves.
    // Build a view matrix with no translation: keep the 3 x 3 rotation part of V, with mat4(mat3(V)).
    // Use it instead of V below.
    mat4 Vsky = V;
    vec4 clip = P * Vsky * vec4(vposition, 1.0);

    ///TODO Task 1c: Put the sky on the far plane. After the division by w, the depth is z / w.
    // Replace z by w, with clip.xyww, so that every sky pixel gets the depth 1, behind everything else.
    gl_Position = clip;
}
