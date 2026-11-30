#version 330 core
///--- Per vertex: the mesh of one tree, in its own frame (z up, foot at the origin)
in vec3 vposition;
in vec3 vnormal;
in vec3 vcolor;
///--- Per instance: one value per tree (see Forest.h)
in vec4 place;     ///< x, y, z of the foot of the tree, and its scale
in vec2 vary;      ///< angle around z, and a brightness factor

uniform mat4 V;
uniform mat4 P;

out vec3 fragPos;  ///< world position
out vec3 normal;   ///< world normal
out vec3 albedo;   ///< colour of the bark or the leaves

void main() {
    // Turn the tree around z by its own angle, scale it, and move it to its spot.
    float c = cos(vary.x), s = sin(vary.x);
    mat3 R = mat3(c, s, 0.0,  -s, c, 0.0,  0.0, 0.0, 1.0);   // columns
    fragPos = place.xyz + place.w * (R * vposition);
    normal = R * vnormal;   // a rotation and a uniform scale: the normal only turns
    albedo = vcolor * vary.y;
    gl_Position = P * V * vec4(fragPos, 1.0);
}
