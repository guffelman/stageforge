#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"

layout(location = 0) out vec3 outRay;

void main() {
    vec2 at = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2.0 - 1.0;
    outRay = forward.xyz + right.xyz * at.x + up.xyz * at.y;
    gl_Position = vec4(at, 0.0, 1.0);
}
