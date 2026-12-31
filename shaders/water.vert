#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"

layout(location = 0) in vec3 position;

layout(push_constant) uniform Sheet { vec4 origin; };

layout(location = 0) out vec3 outWorld;

void main() {
    outWorld = position - origin.xyz;
    gl_Position = viewProjection * vec4(outWorld, 1.0);
}
