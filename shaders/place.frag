#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "surface.glsl"

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 color;
layout(location = 4) in vec4 tint;

struct GridLamp {
    vec4 place;
    vec4 color;
    vec4 direction;
};

layout(set = 0, binding = 0) uniform texture2D colorPicture;
layout(set = 0, binding = 1) uniform texture2D glowPicture;
layout(set = 0, binding = 2) uniform texture2D shadowPicture;
layout(set = 1, binding = 0) uniform sampler colorWrap;
layout(set = 1, binding = 1) uniform sampler glowWrap;
layout(set = 1, binding = 2) uniform sampler shadowWrap;
layout(std430, set = 2, binding = 0) readonly buffer Lamps { GridLamp lamps[]; };
layout(std430, set = 2, binding = 1) readonly buffer Cells { uint cells[]; };

layout(location = 0) out vec4 outColor;

const int GRID_SIDE = 64;

float lightReaching(vec3 n) {
    float texel = weather.w;
    vec3 from = world + n * texel * 2.0;
    vec3 at = (shadowProjection * vec4(from, 1.0)).xyz;
    vec2 edge = abs(at.xy);
    float share = smoothstep(0.85, 1.0, max(edge.x, edge.y));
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

vec3 lampLight(vec3 n) {
    ivec2 cell = ivec2(floor((world.xz - grid.xy) / grid.z));
    if (any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, ivec2(GRID_SIDE)))) {
        return vec3(0.0);
    }
    uint header = uint(cell.y * GRID_SIDE + cell.x) * 2u;
    uint first = cells[header];
    uint count = cells[header + 1u];
    vec3 total = vec3(0.0);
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
        float amount = max(dot(n, toLamp), 0.0) * window * window / (meters * meters + 0.05);
        amount *= smoothstep(lamp.direction.w, lamp.color.w, -dot(toLamp, lamp.direction.xyz));
        total += lamp.color.rgb * amount;
    }
    return total;
}

void main() {
    vec4 surface = texture(sampler2D(colorPicture, colorWrap), uv) * color;
    if (surface.a < cut) {
        discard;
    }
    vec3 toEye = eye.xyz - world;
    float range = length(toEye);
    toEye /= max(range, 0.001);
    vec3 n = normalize(normal);
    n = gl_FrontFacing || dot(n, toEye) >= 0.0 ? n : -n;
    vec3 albedo = pow(surface.rgb, vec3(2.2));

    float wet = weather.y * smoothstep(0.5, 0.95, n.y);
    albedo *= 1.0 - 0.45 * wet;
    float facing = max(dot(n, toLight.xyz), 0.0);
    float open = facing > 0.0 ? lightReaching(n) : 0.0;
    vec3 around = mix(below.rgb, above.rgb, n.y * 0.5 + 0.5);
    vec3 lit = albedo * (around + (light.rgb * facing * open + lampLight(n)) / PI);
    if (wet > 0.0) {
        float grazing = pow(1.0 - max(dot(n, toEye), 0.0), 5.0);
        lit = mix(lit, skyLight(reflect(-toEye, n)), wet * (0.04 + 0.7 * grazing));
    }
    lit += glow * pow(texture(sampler2D(glowPicture, glowWrap), uv).rgb, vec3(2.2));

    float meters = range / UNITS_PER_METER;
    float clear = clearThroughFog(eye.y / UNITS_PER_METER, world.y / UNITS_PER_METER, meters);
    lit = mix(skyLight(vec3(-toEye.x, 0.02, -toEye.z)), lit, clear);
    outColor = vec4(mix(toScreen(lit), tint.rgb, tint.a), surface.a);
}
