#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 uv01;
layout(location = 4) in vec4 color0;
layout(location = 7) in vec4 row0;
layout(location = 8) in vec4 row1;
layout(location = 9) in vec4 row2;
layout(location = 10) in vec4 tint;

layout(location = 0) out vec3 outWorld;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec2 outUv;
layout(location = 3) out vec4 outColor;
layout(location = 4) out vec4 outTint;

void main() {
    vec4 local = vec4(position, 1.0);
    outWorld = vec3(dot(row0, local), dot(row1, local), dot(row2, local));
    mat3 facing = mat3(cross(row1.xyz, row2.xyz), cross(row2.xyz, row0.xyz), cross(row0.xyz, row1.xyz));
    float side = sign(dot(row0.xyz, facing[0]));
    outNormal = side * vec3(dot(facing[0], normal), dot(facing[1], normal), dot(facing[2], normal));
    outUv = uv01.xy;
    outColor = color0;
    outTint = tint;
    gl_Position = viewProjection * vec4(outWorld, 1.0);
}
