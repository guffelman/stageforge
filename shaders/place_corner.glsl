#include "place_light.glsl"
#include "surface.glsl"

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 uv01;
layout(location = 3) in vec4 uv23;
layout(location = 4) in vec4 color0;
layout(location = 5) in vec4 color1;

layout(set = 0, binding = 6) uniform texture2D palettePicture;
layout(set = 1, binding = 6) uniform sampler paletteWrap;

layout(location = 0) out vec3 outWorld;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec2 outUv;
layout(location = 3) out vec4 outColor;
layout(location = 4) out vec4 outTint;
layout(location = 5) flat out vec4 outOwn;
layout(location = 6) out vec3 outPalette;
layout(location = 7) flat out vec2 outPart;
layout(location = 8) centroid out vec3 outDirt;
layout(location = 9) centroid out vec2 outHeight;

layout(std430, set = 2, binding = 2) readonly buffer Rules { uint words[]; };

const uint HEIGHT_PLACE = 64u;

const float DECAL_NEARER = 1.0005;
const float STRAND_HALF = 1.25;
const float LEAST_STRAND_PIXELS = 0.6;

vec3 paletteColor(int row) {
    if ((marks & HAS_PALETTE) == 0u) {
        return vec3(1.0);
    }
    ivec2 last = textureSize(sampler2D(palettePicture, paletteWrap), 0) - 1;
    int column = int(color1[(marks >> CHANNEL_SHIFT) & 3u] * 255.0 + 0.5);
    vec3 color = texelFetch(sampler2D(palettePicture, paletteWrap), min(ivec2(column, row), last), 0).rgb;
    return pow(color, vec3(2.2));
}

vec2 heightUv() {
    if ((marks & HAS_HEIGHT) == 0u) {
        return vec2(0.0);
    }
    uint set = (marks >> HEIGHT_SET_SHIFT) & 3u;
    vec4 pair = set < 2u ? uv01 : uv23;
    uint at = ruleIndex * RULE_WORDS + HEIGHT_PLACE;
    vec4 place = uintBitsToFloat(uvec4(words[at], words[at + 1u], words[at + 2u], words[at + 3u]));
    return ((set & 1u) == 0u ? pair.xy : pair.zw) * place.xy + place.zw;
}

void stand(vec4 row0, vec4 row1, vec4 row2) {
    vec4 local = vec4(position, 1.0);
    outWorld = vec3(dot(row0, local), dot(row1, local), dot(row2, local));
    mat3 facing = mat3(cross(row1.xyz, row2.xyz), cross(row2.xyz, row0.xyz), cross(row0.xyz, row1.xyz));
    float side = sign(dot(row0.xyz, facing[0]));
    outNormal = side * vec3(dot(facing[0], normal), dot(facing[1], normal), dot(facing[2], normal));
    if ((marks & IS_STRAND) != 0u) {
        vec3 along = normalize(vec3(dot(row0.xyz, normal), dot(row1.xyz, normal), dot(row2.xyz, normal)));
        vec3 toEye = eye.xyz - outWorld;
        vec3 across = normalize(cross(along, toEye) + vec3(1e-6, 0.0, 0.0));
        float reach = max(STRAND_HALF, LEAST_STRAND_PIXELS * grid.w * length(toEye));
        outWorld += across * (sign(uv01.x) * reach);
        outNormal = normalize(cross(across, along)) + across * sign(uv01.x);
    }
    outUv = uv01.xy;
    outPart = stepPart(distance(eye.xyz, vec3(row0.w, row1.w, row2.w)));
    outColor = color0;
    vec2 dirtUv = dirtSet() == 0u ? uv01.xy : uv01.zw;
    outDirt = vec3(dirtUv * dirtPlace.xy + dirtPlace.zw, color1.a);
    outHeight = heightUv();
    gl_Position = viewProjection * vec4(outWorld, 1.0);
    if (kind == DECAL) {
        gl_Position.z *= DECAL_NEARER;
    }
}
