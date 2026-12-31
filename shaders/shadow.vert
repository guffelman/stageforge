#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "surface.glsl"

layout(location = 0) in vec3 position;
layout(location = 2) in vec4 uv01;
layout(location = 7) in vec4 row0;
layout(location = 8) in vec4 row1;
layout(location = 9) in vec4 row2;

layout(location = 0) out vec2 outUv;
layout(location = 1) flat out vec2 outPart;

void main() {
    vec4 local = vec4(position, 1.0);
    vec3 world = vec3(dot(row0, local), dot(row1, local), dot(row2, local));
    outUv = uv01.xy;
    outPart = stepPart(distance(eye.xyz, vec3(row0.w, row1.w, row2.w)));
    gl_Position = shadowProjection * vec4(world, 1.0);
}
