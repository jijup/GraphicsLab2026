#version 330 core
in vec3 dir;                ///< direction from the camera, in the world (Z-up)

uniform samplerCube sky;    ///< the cube map

out vec4 color;

void main() {
    // A cube map is read with a direction, not with (u, v). Its length does not matter.
    color = vec4(texture(sky, dir).rgb, 1.0);
}
