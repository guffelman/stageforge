#version 450
#extension GL_GOOGLE_include_directive : require
#include "light.glsl"

#ifndef STORAGE
#define STORAGE 0
#endif

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 uv01;
layout(location = 3) in vec4 uv23;
layout(location = 4) in vec4 color0;
layout(location = 5) in vec4 color1;
layout(location = 6) in uint bone;
layout(location = 7) in vec4 row0;
layout(location = 8) in vec4 row1;
layout(location = 9) in vec4 row2;
layout(location = 10) in vec4 tint;
layout(location = 11) in vec4 ambient;

struct VertexMaterial {
    uint texGenCount;
    uint mayaMatrices;
    vec2 center;
    vec4 matColor[2];
    vec4 ambColor[2];
    uvec4 channels;
    uvec4 texGens[2];
    vec4 matrices[16];
    uvec4 projections[2];
    vec4 projector[3];
};

layout(std430, set = 0, binding = STORAGE) readonly buffer Materials { VertexMaterial materials[]; };
layout(std430, set = 0, binding = STORAGE + 1) readonly buffer Bones { vec4 bones[]; };

layout(set = 1, binding = 0) uniform Frame {
    mat4 viewProjection;
    vec4 viewRows[3];
};
layout(set = 1, binding = 1) uniform Draw {
    uint materialIndex;
    uint firstBone;
    uint skinned;
    uint ground;
};
layout(set = 1, binding = 2) uniform Light { LightState light; };

const uint GX_TG_POS = 0u;
const uint GX_TG_NRM = 1u;
const uint GX_TG_TEX1 = 5u;
const uint GX_TG_TEX2 = 6u;
const uint GX_TG_TEX3 = 7u;
const uint GX_TG_SRTG = 10u;
const uint GX_TG_COLOR0 = 19u;
const uint ENVIRONMENT_MAP = 1u;
const uint SCREEN_PROJECTION = 2u;
const uint WORLD_PROJECTION = 3u;

layout(location = 0) out vec3 coords[8];
layout(location = 8) out vec4 raster0;
layout(location = 9) out vec4 raster1;
layout(location = 10) out vec4 outTint;
layout(location = 11) out float depth;

vec3 rotate(vec4 a, vec4 b, vec4 c, vec3 v) {
    return vec3(dot(a.xyz, v), dot(b.xyz, v), dot(c.xyz, v));
}

vec4 lightChannel(uint channel, vec4 vertexColor, int slot, vec3 world, vec3 worldNormal) {
    vec4 color = (channel & 2u) != 0u ? vertexColor : materials[materialIndex].matColor[slot];
    if ((channel & 1u) == 0u) {
        return color;
    }
    vec4 total = materials[materialIndex].ambColor[slot];
    if (slot == 0) {
        total = ground < 4u ? light.ground[ground] : light.actor;
        if (ambient.w > 0.0) {
            vec3 shaded = -ambient.rgb * light.ground[0].rgb;
            total = vec4(mix(ambient.rgb, shaded, lessThan(ambient.rgb, vec3(0.0))), 1.0);
        }
    }
    if ((channel & 4u) != 0u) {
        total = vertexColor;
    }
    uint mask = (channel >> 8) & 255u;
    uint diffuse = (channel >> 16) & 3u;
    uint attenuation = (channel >> 18) & 3u;
    for (int index = 0; index < 8; ++index) {
        if ((mask & (1u << index)) == 0u) {
            continue;
        }
        Lamp lamp = light.lamps[index];
        vec3 toLight = lamp.position.xyz - world;
        float range = length(toLight);
        toLight /= max(range, 0.0001);
        float amount = 1.0;
        if (diffuse != 0u) {
            amount = dot(toLight, worldNormal);
            amount = diffuse == 2u ? max(amount, 0.0) : amount;
        }
        if (attenuation == 1u) {
            float cosine = max(dot(toLight, lamp.direction.xyz), 0.0);
            float cone = max(dot(lamp.cone.xyz, vec3(1.0, cosine, cosine * cosine)), 0.0);
            amount *= cone / max(dot(lamp.falloff.xyz, vec3(1.0, range, range * range)), 0.0001);
        }
        total += lamp.color * amount;
    }
    return color * clamp(total, 0.0, 1.0);
}

vec4 rasterColor(uint colorChannel, uint alphaChannel, vec4 vertexColor, int slot, vec3 world,
                 vec3 worldNormal) {
    vec4 lit = lightChannel(colorChannel, vertexColor, slot, world, worldNormal);
    if (alphaChannel != colorChannel) {
        lit.a = lightChannel(alphaChannel, vertexColor, slot, world, worldNormal).a;
    }
    return lit;
}

vec3 texCoord(int index, vec3 local, vec3 worldNormal, vec3 world) {
    uint gen = materials[materialIndex].texGens[index / 4][index % 4];
    uint type = gen & 255u;
    uint source = (gen >> 8) & 255u;
    uint matrix = (gen >> 16) & 255u;
    if (type == GX_TG_SRTG) {
        return vec3(source == GX_TG_COLOR0 ? raster0.xy : raster1.xy, 1.0);
    }
    vec4 value = vec4(uv01.xy, 1.0, 1.0);
    if (source == GX_TG_POS) {
        value = vec4(local, 1.0);
    } else if (source == GX_TG_NRM) {
        value = vec4(normal, 1.0);
    } else if (source == GX_TG_TEX1) {
        value = vec4(uv01.zw, 1.0, 1.0);
    } else if (source == GX_TG_TEX2) {
        value = vec4(uv23.xy, 1.0, 1.0);
    } else if (source == GX_TG_TEX3) {
        value = vec4(uv23.zw, 1.0, 1.0);
    }
    if (matrix > 7u) {
        return value.xyz;
    }
    uint projection = materials[materialIndex].projections[matrix / 4][matrix % 4];
    if (projection == ENVIRONMENT_MAP) {
        vec3 seen = rotate(viewRows[0], viewRows[1], viewRows[2], worldNormal);
        value = vec4(seen.x * 0.5 + 0.5, 0.5 - seen.y * 0.5, 0.0, 1.0);
    } else if (projection == SCREEN_PROJECTION) {
        vec2 screen = gl_Position.xy / gl_Position.w;
        return vec3(screen.x * 0.5 + 0.5, 0.5 - screen.y * 0.5, 1.0);
    }
    vec4 s = materials[materialIndex].matrices[matrix * 2u];
    vec4 t = materials[materialIndex].matrices[matrix * 2u + 1u];
    if (projection == WORLD_PROJECTION) {
        vec4 at = vec4(world, 1.0);
        vec3 projected = vec3(dot(materials[materialIndex].projector[0], at),
                              dot(materials[materialIndex].projector[1], at),
                              dot(materials[materialIndex].projector[2], at));
        return vec3(dot(s.xyw, projected), dot(t.xyw, projected), projected.z);
    }
    return vec3(dot(s, value), dot(t, value), 1.0);
}

void main() {
    vec4 local = vec4(position, 1.0);
    vec3 localNormal = normal;
    if (skinned != 0u) {
        uint first = (firstBone + bone + uint(max(ambient.w - 1.0, 0.0))) * 3u;
        vec4 a = bones[first];
        vec4 b = bones[first + 1u];
        vec4 c = bones[first + 2u];
        localNormal = rotate(a, b, c, normal);
        local = vec4(dot(a, local), dot(b, local), dot(c, local), 1.0);
    }
    vec3 world = vec3(dot(row0, local), dot(row1, local), dot(row2, local));
    vec3 worldNormal = rotate(row0, row1, row2, localNormal);
    worldNormal = dot(worldNormal, worldNormal) > 0.0 ? normalize(worldNormal) : vec3(0.0);
    gl_Position = viewProjection * vec4(world, 1.0);
    depth = gl_Position.w;
    outTint = tint;

    uvec4 channels = materials[materialIndex].channels;
    raster0 = rasterColor(channels.x, channels.y, color0, 0, world, worldNormal);
    raster1 = rasterColor(channels.z, channels.w, color1, 1, world, worldNormal);
    int texGenCount = int(materials[materialIndex].texGenCount);
    for (int index = 0; index < 8; ++index) {
        coords[index] = index < texGenCount ? texCoord(index, local.xyz, worldNormal, world)
                                            : vec3(0.0, 0.0, 1.0);
    }
}
