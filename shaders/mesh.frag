#version 450
#extension GL_GOOGLE_include_directive : require
#include "draw.glsl"
#include "light.glsl"

#ifdef MATERIAL_EFFECT
#define sampler SamplerState
#define texture2D Texture2D
#define SAMPLE(image, wrap, at) image.Sample(wrap, at)
#else
#define SAMPLE(image, wrap, at) texture(sampler2D(image, wrap), at)
#endif

layout(location = 0) in vec3 coords[8];
layout(location = 8) in vec4 raster0;
layout(location = 9) in vec4 raster1;
layout(location = 10) flat in vec4 tint;
layout(location = 11) in float depth;

struct PixelMaterial {
    uint stageCount;
    uint alphaTest;
    uint fog;
    uint effect;
    vec4 colors[4];
    vec4 konst[4];
    uvec4 swaps;
    uvec4 stages[16];
};

layout(set = 0, binding = 0) uniform texture2D image0;
layout(set = 0, binding = 1) uniform texture2D image1;
layout(set = 0, binding = 2) uniform texture2D image2;
layout(set = 0, binding = 3) uniform texture2D image3;
layout(set = 0, binding = 4) uniform texture2D image4;
layout(set = 0, binding = 5) uniform texture2D image5;
layout(set = 0, binding = 6) uniform texture2D image6;
layout(set = 0, binding = 7) uniform texture2D image7;
layout(set = 1, binding = 0) uniform sampler wrap0;
layout(set = 1, binding = 1) uniform sampler wrap1;
layout(set = 1, binding = 2) uniform sampler wrap2;
layout(set = 1, binding = 3) uniform sampler wrap3;
layout(set = 1, binding = 4) uniform sampler wrap4;
layout(set = 1, binding = 5) uniform sampler wrap5;
layout(set = 1, binding = 6) uniform sampler wrap6;
layout(set = 1, binding = 7) uniform sampler wrap7;
layout(std430, set = 2, binding = 2) readonly buffer Materials { PixelMaterial materials[]; };

layout(set = 3, binding = 1) uniform Light { LightState light; };

layout(location = 0) out vec4 outColor;

const uint MA01 = 1u;
const uint MA03 = 3u;
const uint MA09 = 9u;
const uint MA13 = 13u;
const uint MA14 = 14u;
const uint MA16 = 16u;
const uint GRASS = 100u;
const uint FOG_TO_WHITE = 6u;
const uint FOG_TO_BLACK = 7u;
const float TINT_SOLID = 2.0;
const float TINT_WIRE = 3.0;
const float TINT_SURFACE = 4.0;
const float TINT_GHOST = 5.0;
const float GHOST_SHARE = 0.3;
const float WIRE_PIXELS = 1.6;

vec4 registers[4];
vec4 konst[4];
vec4 texel;
vec4 raster;

vec4 sampleMap(uint map, uint coord) {
    if (map > 7u) {
        return vec4(1.0);
    }
    vec2 at = coord < 8u ? coords[coord].xy / coords[coord].z : vec2(0.0);
    switch (map) {
        case 0u: return SAMPLE(image0, wrap0, at);
        case 1u: return SAMPLE(image1, wrap1, at);
        case 2u: return SAMPLE(image2, wrap2, at);
        case 3u: return SAMPLE(image3, wrap3, at);
        case 4u: return SAMPLE(image4, wrap4, at);
        case 5u: return SAMPLE(image5, wrap5, at);
        case 6u: return SAMPLE(image6, wrap6, at);
        default: return SAMPLE(image7, wrap7, at);
    }
}

vec4 swizzle(vec4 value, uint table) {
    uint order = materials[materialIndex].swaps[table & 3u];
    return vec4(value[order & 3u], value[(order >> 2) & 3u], value[(order >> 4) & 3u],
                value[(order >> 6) & 3u]);
}

vec3 konstColor(uint pick) {
    if (pick < 8u) {
        return vec3(1.0 - float(pick) / 8.0);
    }
    if (pick < 12u) {
        return vec3(1.0);
    }
    if (pick < 16u) {
        return konst[pick - 12u].rgb;
    }
    return vec3(konst[pick & 3u][(pick - 16u) >> 2]);
}

float konstAlpha(uint pick) {
    if (pick < 8u) {
        return 1.0 - float(pick) / 8.0;
    }
    return pick < 16u ? 1.0 : konst[pick & 3u][(pick - 16u) >> 2];
}

vec3 colorInput(uint pick, vec3 constant) {
    if (pick < 8u) {
        vec4 value = registers[pick >> 1];
        return (pick & 1u) == 0u ? value.rgb : value.aaa;
    }
    switch (pick) {
        case 8u: return texel.rgb;
        case 9u: return texel.aaa;
        case 10u: return raster.rgb;
        case 11u: return raster.aaa;
        case 12u: return vec3(1.0);
        case 13u: return vec3(0.5);
        case 14u: return constant;
        default: return vec3(0.0);
    }
}

float alphaInput(uint pick, float constant) {
    if (pick < 4u) {
        return registers[pick].a;
    }
    switch (pick) {
        case 4u: return texel.a;
        case 5u: return raster.a;
        case 6u: return constant;
        default: return 0.0;
    }
}

float tevBias(uint code) { return code == 1u ? 0.5 : code == 2u ? -0.5 : 0.0; }
float tevScale(uint code) { return code == 1u ? 2.0 : code == 2u ? 4.0 : code == 3u ? 0.5 : 1.0; }
vec3 toBytes(vec3 value) { return floor(value * 255.0 + 0.5); }

bvec3 compare(uint operation, vec3 a, vec3 b) {
    vec3 x = toBytes(a);
    vec3 y = toBytes(b);
    float left = x.r;
    float right = y.r;
    uint width = (operation - 8u) >> 1;
    if (width == 1u) {
        left = x.g * 256.0 + x.r;
        right = y.g * 256.0 + y.r;
    } else if (width == 2u) {
        left = x.b * 65536.0 + x.g * 256.0 + x.r;
        right = y.b * 65536.0 + y.g * 256.0 + y.r;
    } else if (width == 3u) {
        return (operation & 1u) == 0u ? greaterThan(x, y) : equal(x, y);
    }
    return bvec3((operation & 1u) == 0u ? left > right : left == right);
}

vec3 combine(uint op, vec3 a, vec3 b, vec3 c, vec3 d) {
    uint operation = op & 15u;
    vec3 value;
    if (operation >= 8u) {
        value = d + mix(vec3(0.0), c, compare(operation, a, b));
    } else {
        vec3 mixed = mix(a, b, c);
        value = (operation == 1u ? d - mixed : d + mixed) + tevBias((op >> 4) & 3u);
        value *= tevScale((op >> 6) & 3u);
    }
    return (op & 256u) != 0u ? clamp(value, 0.0, 1.0) : clamp(value, -4.0, 4.0);
}

void runStage(uvec4 stage) {
    uint picks = stage.x;
    texel = swizzle(sampleMap((stage.z >> 8) & 255u, stage.z & 255u), (stage.w >> 24) & 3u);
    uint channel = (stage.z >> 16) & 255u;
    raster = vec4(0.0);
    if (channel < 6u) {
        raster = swizzle((channel & 1u) == 0u ? raster0 : raster1, (stage.w >> 16) & 3u);
    }
    vec3 constant = konstColor(stage.w & 31u);
    float constantAlpha = konstAlpha((stage.w >> 8) & 31u);
    vec3 a = clamp(colorInput(picks & 15u, constant), 0.0, 1.0);
    vec3 b = clamp(colorInput((picks >> 4) & 15u, constant), 0.0, 1.0);
    vec3 c = clamp(colorInput((picks >> 8) & 15u, constant), 0.0, 1.0);
    vec3 d = colorInput((picks >> 12) & 15u, constant);
    float e = clamp(alphaInput((picks >> 16) & 7u, constantAlpha), 0.0, 1.0);
    float f = clamp(alphaInput((picks >> 19) & 7u, constantAlpha), 0.0, 1.0);
    float g = clamp(alphaInput((picks >> 22) & 7u, constantAlpha), 0.0, 1.0);
    float h = alphaInput((picks >> 25) & 7u, constantAlpha);
    uint colorOp = stage.y & 65535u;
    uint alphaOp = stage.y >> 16;
    vec3 rgb = combine(colorOp, a, b, c, d);
    float alpha = combine(alphaOp, vec3(e), vec3(f), vec3(g), vec3(h)).r;
    registers[(colorOp >> 9) & 3u].rgb = rgb;
    registers[(alphaOp >> 9) & 3u].a = alpha;
}

bool compareAlpha(uint operation, float value, float limit) {
    switch (operation) {
        case 0u: return false;
        case 1u: return value < limit;
        case 2u: return value == limit;
        case 3u: return value <= limit;
        case 4u: return value > limit;
        case 5u: return value != limit;
        case 6u: return value >= limit;
        default: return true;
    }
}

bool passesAlphaTest(float alpha) {
    uint test = materials[materialIndex].alphaTest;
    float value = floor(clamp(alpha, 0.0, 1.0) * 255.0 + 0.5);
    bool first = compareAlpha(test & 7u, value, float((test >> 8) & 255u));
    bool second = compareAlpha((test >> 3) & 7u, value, float((test >> 16) & 255u));
    switch ((test >> 6) & 3u) {
        case 0u: return first && second;
        case 1u: return first || second;
        case 2u: return first != second;
        default: return first == second;
    }
}

void applyEffect(uint effect) {
    if (isActor != 0u) {
        registers[1] = vec4(0.0);
        konst[0] = vec4(0.0);
    }
    switch (effect) {
        case MA01:
            konst[1] = vec4(light.cloudShadow, 0.0, 0.0, 0.0);
            break;
        case MA03:
            registers[2] = light.ground[2];
            konst[3] = vec4(0.0, 0.0, 0.0, light.ground[1].a);
            break;
        case MA09:
            konst[1] = vec4(0.96, 0.96, 0.96, 1.0);
            break;
        case MA13:
            registers[2] = light.ground[3];
            break;
        case MA14:
            registers[2] = vec4(light.fogColor.rgb, 1.0);
            konst[3] = vec4(0.0, 0.0, 0.0, light.ground[3].a);
            break;
        case MA16:
            registers[2] = light.ground[1];
            konst[1] = vec4(light.cloudShadow, 0.0, 0.0, 0.0);
            konst[3] = vec4(0.0, 0.0, 0.0, light.ground[3].a);
            break;
        case GRASS:
            registers[2] = light.shine;
            break;
    }
}

vec4 solidSurface() {
    vec3 corner = vec3(raster1.xy, 1.0 - raster1.x - raster1.y);
    vec3 width = fwidth(corner);
    vec3 away = smoothstep(vec3(0.0), width * WIRE_PIXELS, corner);
    float edge = 1.0 - min(min(away.x, away.y), away.z);
    edge *= clamp(1.0 - 4.0 * max(max(width.x, width.y), width.z), 0.0, 1.0);
    return vec4(raster0.rgb * (1.0 - 0.5 * edge), mix(raster0.a, 0.9, edge));
}

#ifdef MATERIAL_EFFECT
struct Pixel {
    vec4 position;
    vec2 texCoord0;
    vec4 color0;
};

vec4 colored(vec4 prev) {
    vec2 texUV0 = coords[0].xy / coords[0].z;
    vec4 rasColor = raster0;
    Pixel input = Pixel(gl_FragCoord - vec4(viewCorner, 0.0, 0.0), texUV0, raster0);
    float u_time = seconds;
    float u_resolutionX = viewSize.x;
    float u_resolutionY = viewSize.y;
    vec4 u_fogColor = light.fogColor;
    vec4 u_fogParams = vec4(1.0);
    float amount = 0.0;
    {
EFFECT_TEXT
    }
    return prev;
}
#else
vec4 colored(vec4 color) { return color; }
#endif

void main() {
    if (tint.a >= TINT_GHOST) {
        outColor = vec4(tint.rgb, GHOST_SHARE);
        return;
    }
    if (tint.a >= TINT_SURFACE) {
        outColor = solidSurface();
        return;
    }
    if (tint.a >= TINT_WIRE) {
        vec2 width = fwidth(raster1.xy) * WIRE_PIXELS;
        vec2 inset = min(raster1.xy, 1.0 - raster1.xy);
        if (inset.x > width.x && inset.y > width.y) {
            discard;
        }
        outColor = vec4(tint.rgb, 1.0);
        return;
    }
    if (tint.a >= TINT_SOLID) {
        outColor = vec4(tint.rgb * raster0.rgb, 1.0);
        return;
    }
    for (int index = 0; index < 4; ++index) {
        registers[(index + 1) & 3] = materials[materialIndex].colors[index];
        konst[index] = materials[materialIndex].konst[index];
    }
    applyEffect(materials[materialIndex].effect);
    for (uint index = 0u; index < materials[materialIndex].stageCount; ++index) {
        runStage(materials[materialIndex].stages[index]);
    }
    vec4 result = clamp(registers[0], 0.0, 1.0);
    if (!passesAlphaTest(result.a)) {
        discard;
    }
    uint fogType = materials[materialIndex].fog;
    if (fogType != 0u) {
        float span = max(light.fogEnd - light.fogStart, 1.0);
        float fog = clamp((depth - light.fogStart) / span, 0.0, 1.0);
        vec3 color = fogType == FOG_TO_BLACK   ? vec3(0.0)
                     : fogType == FOG_TO_WHITE ? vec3(1.0)
                                               : light.fogColor.rgb;
        result.rgb = mix(result.rgb, color, fog);
    }
    result = colored(result);
    outColor = vec4(mix(result.rgb, tint.rgb, tint.a), result.a);
}
