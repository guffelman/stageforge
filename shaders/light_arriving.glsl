struct GridLamp {
    vec4 place;
    vec4 color;
    vec4 direction;
};

layout(std430, set = 2, binding = 0) readonly buffer Lamps { GridLamp lamps[]; };
layout(std430, set = 2, binding = 1) readonly buffer Cells { uint cells[]; };

#include "near_air.glsl"

const int GRID_SIDE = 64;
const float CLEAR_STRAIGHT = 0.04;
const float WATER_ROUGH = 0.07;
const float GLASS_ROUGH = 0.05;

float lightReaching(vec3 n) {
    float texel = weather.w;
    vec3 from = world + n * texel * 2.0;
    vec3 at = (shadowProjection * vec4(from, 1.0)).xyz;
    vec2 edge = abs(at.xy);
    float share = smoothstep(0.85, 1.0, max(max(edge.x, edge.y), at.z * 2.0 - 1.0));
    if (share >= 1.0) {
        return 1.0;
    }
    vec2 size = vec2(textureSize(sampler2D(shadowPicture, shadowWrap), 0));
    vec2 middle = vec2(at.x * 0.5 + 0.5, 0.5 - at.y * 0.5) * size - 0.5;
    vec2 part = fract(middle);
    ivec2 first = ivec2(floor(middle));
    float open = 0.0;
    for (int y = -1; y <= 2; ++y) {
        for (int x = -1; x <= 2; ++x) {
            vec2 weight = clamp(vec2(x == -1 ? 1.0 - part.x : x == 2 ? part.x : 1.0,
                                     y == -1 ? 1.0 - part.y : y == 2 ? part.y : 1.0), 0.0, 1.0);
            ivec2 cell = clamp(first + ivec2(x, y), ivec2(0), ivec2(size) - 1);
            float depth = texelFetch(sampler2D(shadowPicture, shadowWrap), cell, 0).r;
            open += weight.x * weight.y * (at.z <= depth + 0.0004 ? 1.0 : 0.0);
        }
    }
    return mix(open / 9.0, 1.0, share);
}

struct Light {
    vec3 soft;
    vec3 shine;
};

Light lampLight(Shiny s, bool shines) {
    Light total = Light(vec3(0.0), vec3(0.0));
    ivec2 cell = ivec2(floor((world.xz - grid.xy) / grid.z));
    if (any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, ivec2(GRID_SIDE)))) {
        return total;
    }
    uint header = uint(cell.y * GRID_SIDE + cell.x) * 2u;
    uint first = cells[header];
    uint count = cells[header + 1u];
    for (uint index = 0u; index < count; ++index) {
        GridLamp lamp = lamps[cells[first + index]];
        vec3 toLamp = lamp.place.xyz - world;
        float range = length(toLamp);
        float share = range / max(lamp.place.w, 1.0);
        if (share >= 1.0) {
            continue;
        }
        toLamp /= max(range, 0.001);
        float window = 1.0 - share * share * share * share;
        float meters = range / UNITS_PER_METER;
        float amount = window * window / (meters * meters + 0.05);
        amount *= smoothstep(lamp.direction.w, lamp.color.w, -dot(toLamp, lamp.direction.xyz));
        total.soft += lamp.color.rgb * amount * max(dot(s.n, toLamp), 0.0);
        if (shines) {
            total.shine += lamp.color.rgb * amount * shineFrom(s, toLamp);
        }
    }
    return total;
}

vec3 rippled() {
    vec2 at = world.xz / UNITS_PER_METER;
    vec2 slope = vec2(0.0);
    float size = 0.9;
    for (int wave = 0; wave < 3; ++wave) {
        vec2 spot = at * size + float(wave) * 7.3;
        float here = noise(spot);
        slope += vec2(noise(spot + vec2(0.1, 0.0)) - here, noise(spot + vec2(0.0, 0.1)) - here);
        size *= 2.7;
    }
    float calm = 1.0 / (1.0 + length(eye.xyz - world) / (40.0 * UNITS_PER_METER));
    return normalize(vec3(-slope.x * 0.35 * calm, 1.0, -slope.y * 0.35 * calm));
}

vec3 throughAir(vec3 lit, vec3 toEye, float range) {
    if (hasNearAir()) {
        lit = throughNear(lit, -toEye, range / UNITS_PER_METER);
    }
    float clear = clearThroughFog(eye.y / UNITS_PER_METER, world.y / UNITS_PER_METER, range / UNITS_PER_METER);
    return mix(skyLight(vec3(-toEye.x, 0.02, -toEye.z)), lit, clear);
}
