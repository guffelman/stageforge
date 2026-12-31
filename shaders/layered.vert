#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "surface.glsl"

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 uv01;
layout(location = 3) in vec4 uv23;
layout(location = 4) in vec4 color0;
layout(location = 5) in vec4 color1;
layout(location = 7) in vec4 row0;
layout(location = 8) in vec4 row1;
layout(location = 9) in vec4 row2;
layout(location = 10) in vec4 tint;
layout(location = 11) in vec4 own;

layout(std430, set = 2, binding = 2) readonly buffer Rules { uint words[]; };

layout(location = 0) out vec3 outWorld;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec4 outUv01;
layout(location = 3) out vec4 outUv23;
layout(location = 4) out vec4 outColor0;
layout(location = 5) out vec4 outColor1;
layout(location = 6) out vec4 outTint;
layout(location = 7) flat out vec4 outOwn;
layout(location = 9) flat out vec2 outPart;
layout(location = 10) out vec3 outPalettes[4];

const float DECAL_NEARER = 1.0005;
const uint COLUMN = 14u;
const uint LAYER_WORDS = 28u;
const uint LAYER_COUNT = 131u;
const uint PALETTE_START = 130u;
const uint PALETTE_SIZE = 133u;

vec3 paletteColor(uint layer) {
    uint rule = ruleIndex * RULE_WORDS;
    if ((marks & HAS_PALETTE) == 0u || layer >= words[rule + LAYER_COUNT]) {
        return vec3(1.0);
    }
    uint column = words[rule + layer * LAYER_WORDS + COLUMN];
    uvec2 size = uvec2(words[rule + PALETTE_SIZE] & 0xFFFFu, words[rule + PALETTE_SIZE] >> 16u);
    uvec2 cell = uvec2((column < 4u ? color0 : color1)[column & 3u] * 255.0 + 0.5, paletteRowOf(own));
    cell = min(cell, size - 1u);
    return pow(unpackUnorm4x8(words[words[rule + PALETTE_START] + cell.y * size.x + cell.x]).rgb, vec3(2.2));
}

void main() {
    vec4 local = vec4(position, 1.0);
    outWorld = vec3(dot(row0, local), dot(row1, local), dot(row2, local));
    mat3 facing = mat3(cross(row1.xyz, row2.xyz), cross(row2.xyz, row0.xyz), cross(row0.xyz, row1.xyz));
    float side = sign(dot(row0.xyz, facing[0]));
    outNormal = side * vec3(dot(facing[0], normal), dot(facing[1], normal), dot(facing[2], normal));
    outUv01 = uv01;
    outPart = stepPart(distance(eye.xyz, vec3(row0.w, row1.w, row2.w)));
    outUv23 = uv23;
    outColor0 = vec4(pow(color0.rgb, vec3(2.2)), color0.a);
    outColor1 = color1;
    outTint = tint;
    outOwn = ownColorOf(own);
    for (uint layer = 0u; layer < 4u; ++layer) {
        outPalettes[layer] = paletteColor(layer);
    }
    gl_Position = viewProjection * vec4(outWorld, 1.0);
    if (kind == DECAL) {
        gl_Position.z *= DECAL_NEARER;
    }
}
