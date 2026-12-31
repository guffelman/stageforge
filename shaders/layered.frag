#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "sky_light.glsl"
#include "surface.glsl"
#include "shine.glsl"
#include "layers.glsl"

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 uv01;
layout(location = 3) in vec4 uv23;
layout(location = 4) centroid in vec4 corner0;
layout(location = 5) centroid in vec4 corner1;
layout(location = 6) in vec4 tint;
layout(location = 7) flat in vec4 own;

layout(set = 0, binding = 0) uniform texture2D picture0;
layout(set = 0, binding = 1) uniform texture2D picture1;
layout(set = 0, binding = 2) uniform texture2D picture2;
layout(set = 0, binding = 3) uniform texture2D picture3;
layout(set = 0, binding = 4) uniform texture2D picture4;
layout(set = 0, binding = 5) uniform texture2D picture5;
layout(set = 0, binding = 6) uniform texture2D picture6;
layout(set = 0, binding = 7) uniform texture2D picture7;
layout(set = 0, binding = 8) uniform texture2D picture8;
layout(set = 0, binding = 9) uniform texture2D picture9;
layout(set = 0, binding = 10) uniform texture2D picture10;
layout(set = 0, binding = 11) uniform texture2D picture11;
layout(set = 0, binding = 12) uniform texture2D picture12;
layout(set = 0, binding = 13) uniform texture2D picture13;
layout(set = 0, binding = 14) uniform texture2D picture14;
layout(set = 0, binding = 15) uniform texture2D shadowPicture;
layout(set = 1, binding = 0) uniform sampler repeats;
layout(set = 1, binding = 1) uniform sampler shadowWrap;
layout(std430, set = 2, binding = 2) readonly buffer Rules { Rule rules[]; };

layout(location = 9) flat in vec2 part;
layout(location = 10) centroid in vec3 palettes[4];
layout(location = 0) out vec4 outColor;

#include "lit_surface.glsl"
#include "step_blend.glsl"

struct Spot {
    vec2 uv;
    vec2 right;
    vec2 down;
};

struct Sampled {
    vec4 color;
    vec3 normal;
    vec4 detail;
};

const vec4 WHITE = vec4(1.0);
const vec4 BARE = vec4(0.0, 1.0, 1.0, 1.0);

vec2 pairOf(vec4 first, vec4 second, uint set) {
    vec4 both = set < 2u ? first : second;
    return (set & 1u) == 0u ? both.xy : both.zw;
}

vec4 right01;
vec4 right23;
vec4 down01;
vec4 down23;

Spot spotOf(uint set, vec4 place) {
    return Spot(pairOf(uv01, uv23, set) * place.xy + place.zw, pairOf(right01, right23, set) * place.xy,
                pairOf(down01, down23, set) * place.xy);
}

#define PICTURE_CASES(READ_ONE) \
    case 0u: READ_ONE(picture0); \
    case 1u: READ_ONE(picture1); \
    case 2u: READ_ONE(picture2); \
    case 3u: READ_ONE(picture3); \
    case 4u: READ_ONE(picture4); \
    case 5u: READ_ONE(picture5); \
    case 6u: READ_ONE(picture6); \
    case 7u: READ_ONE(picture7); \
    case 8u: READ_ONE(picture8); \
    case 9u: READ_ONE(picture9); \
    case 10u: READ_ONE(picture10); \
    case 11u: READ_ONE(picture11); \
    case 12u: READ_ONE(picture12); \
    case 13u: READ_ONE(picture13); \
    case 14u: READ_ONE(picture14);
#define READ(picture) return textureGrad(sampler2D(picture, repeats), spot.uv, spot.right, spot.down)
#define SIZE(picture) return textureSize(sampler2D(picture, repeats), 0)

vec4 pictureAt(uint slot, Spot spot, vec4 missing) {
    switch (slot) {
        PICTURE_CASES(READ)
    }
    return missing;
}

ivec2 sizeOf(uint slot) {
    switch (slot) {
        PICTURE_CASES(SIZE)
    }
    return ivec2(1);
}

Sampled layerAt(LayerRule rule, Spot spot) {
    uint slots = rule.marks.w;
    Sampled result;
    result.color = pictureAt(slotIn(slots, 0u), spot, WHITE);
    result.color.rgb = pow(result.color.rgb, vec3(2.2));
    result.normal = pictureAt(slotIn(slots, 1u), spot, WHITE).xyz;
    result.detail = pictureAt(slotIn(slots, 2u), spot, BARE);
    return result;
}

vec4 placed(uint slot, uint set, vec4 place, bool clamps) {
    Spot spot = spotOf(set, place);
    if (clamps) {
        spot.uv = kept(spot.uv, sizeOf(slot), true);
    }
    return pictureAt(slot, spot, vec4(0.0));
}

vec4 climbedShares(Rule rule, vec4 own) {
    uint last = rule.sets.w - 1u;
    float along = clamp(own.r * rule.weigh.y + rule.weigh.z, 0.0, 1.0) * float(last);
    uint under = min(uint(along), last - 1u);
    LayerRule over = rule.layers[under + 1u];
    uint overMarks = over.marks.x;
    vec4 pictured = (overMarks & STEP_HAS_PICTURE) != 0u
                        ? placed(slotIn(over.marks.w, 3u), (overMarks >> STEP_SET_SHIFT) & 3u, over.stepPlace,
                                 (overMarks & STEP_CLAMPS) != 0u)
                        : vec4(0.0);
    float share = stepShare(over, pictured, clamp(along - float(under), 0.0, 1.0));
    if ((overMarks & STEP_USES_ALPHA) != 0u) {
        share *= pictureAt(slotIn(over.marks.w, 0u), spotOf(over.marks.y, over.place), WHITE).a;
    }
    float height = max(float(under) + share - own.g, 0.0);
    uint lower = min(uint(height), last - 1u);
    vec4 shares = vec4(0.0);
    shares[lower] = 1.0 - (height - float(lower));
    shares[lower + 1u] = height - float(lower);
    return shares;
}

void main() {
    vec4 color0 = clamp(corner0, 0.0, 1.0);
    vec4 color1 = clamp(corner1, 0.0, 1.0);
    right01 = dFdx(uv01);
    right23 = dFdx(uv23);
    down01 = dFdy(uv01);
    down23 = dFdy(uv23);
    Rule rule = rules[ruleIndex];
    uint ruleMarks = rule.marks.x;
    uint count = rule.sets.w;
    bool isStacked = (ruleMarks & IS_STACKED) != 0u;
    bool hasTint = (ruleMarks & HAS_TINT) != 0u;
    vec4 pictured = (ruleMarks & HAS_WEIGHT) != 0u
                        ? placed(slotIn(rule.marks.z, 0u), rule.sets.x, rule.weightPlace, (ruleMarks & WEIGHT_CLAMPS) != 0u)
                        : vec4(0.0);
    vec3 tintColor =
        hasTint ? pow(placed(slotIn(rule.marks.z, 1u), rule.sets.y, rule.tintPlace, (ruleMarks & TINT_CLAMPS) != 0u).rgb, vec3(2.2))
                : vec3(1.0);
    vec4 shares = vec4(1.0);
    if ((ruleMarks & IS_STEPS) != 0u) {
        shares = climbedShares(rule, color1);
    } else if (!isStacked) {
        shares = flatShares(rule, pictured, color1);
    }

    Spot spots[4];
    for (uint layer = 0u; layer < count; ++layer) {
        spots[layer] = spotOf(rule.layers[layer].marks.y, rule.layers[layer].place);
    }
    Sampled sampled[4];
    vec4 heights = vec4(0.0);
    for (uint layer = 0u; layer < count; ++layer) {
        if (shares[layer] <= 0.0) {
            continue;
        }
        sampled[layer] = layerAt(rule.layers[layer], spots[layer]);
        heights[layer] = sampled[layer].detail.b;
        sampled[layer].color.rgb = tinted(rule.layers[layer], sampled[layer].color.rgb, sampled[layer].detail.a, color0,
                                          tintColor, palettes[layer], hasTint);
    }
    float shown = 1.0;
    if (isStacked) {
        float over = count > 1u ? stackedShare(rule, pictured, color1, sampled[1].color.a) : 0.0;
        if ((ruleMarks & DROPS_CLEAR) != 0u && sampled[0].color.a < CLEAR_LAYER) {
            shown = over;
            over = 1.0;
        }
        shares = vec4(1.0 - over, over, 0.0, 0.0);
    } else if ((ruleMarks & ANY_RISES) != 0u) {
        shares = raisedShares(rule, shares, heights);
    }

    Seen seen = seenFrom(normal);
    vec4 surface = vec4(0.0);
    vec2 look = vec2(0.0);
    vec3 bent = vec3(0.0);
    float mask = 0.0;
    for (uint layer = 0u; layer < count; ++layer) {
        if (shares[layer] <= 0.0) {
            continue;
        }
        uint layerMarks = rule.layers[layer].marks.x;
        surface += shares[layer] * sampled[layer].color;
        look += shares[layer] * ((layerMarks & HAS_DETAIL) != 0u ? sampled[layer].detail.gr : vec2(1.0, 0.0));
        mask += shares[layer] * sampled[layer].detail.a;
        bent += shares[layer] * ((layerMarks & HAS_NORMAL) != 0u ? bumpOf(sampled[layer].normal.xy) : vec3(0.0, 0.0, 1.0));
    }
    surface.a *= shown;
    surface.rgb = recolored(surface.rgb, own, mask);
    if ((marks & HAS_DIRT) != 0u) {
        vec4 dirt = placed(slotIn(rule.marks.z, 2u), dirtSet(), dirtPlace, (marks & DIRT_CLAMPS) != 0u);
        surface.rgb = dirtied(surface.rgb, dirt, (marks & DIRT_BY_SECOND) != 0u ? color1.g : color0.a);
    }
    if ((marks & FADES_BY_CORNER) != 0u) {
        surface.a = covered(surface.a, color0.a);
    }
    gl_SampleMask[0] = stepSamples(part);
    if (surface.a < cut || gl_SampleMask[0] == 0) {
        discard;
    }
    seen.n = bumped(seen.n, world, spots[0].uv, bent);
    Coat coat = Coat(surface.rgb, faded(surface.a), look.x, look.y, 0.0, true);
    outColor = litSurface(seen, coat, vec3(0.0), tint);
}
