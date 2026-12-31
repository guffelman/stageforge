#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "sky_light.glsl"
#include "surface.glsl"
#include "picture_step.glsl"
#include "shine.glsl"

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) centroid in vec4 corner;
layout(location = 4) in vec4 tint;
layout(location = 5) flat in vec4 own;
layout(location = 6) centroid in vec3 palette;
layout(location = 8) centroid in vec3 dirtAt;
layout(location = 9) centroid in vec2 heightAt;

layout(set = 0, binding = 0) uniform texture2D colorPicture;
layout(set = 0, binding = 1) uniform texture2D glowPicture;
layout(set = 0, binding = 2) uniform texture2D shadowPicture;
layout(set = 0, binding = 3) uniform texture2D normalPicture;
layout(set = 0, binding = 4) uniform texture2D surfacePicture;
layout(set = 0, binding = 5) uniform texture2D maskPicture;
layout(set = 0, binding = 7) uniform texture2D dirtPicture;
layout(set = 0, binding = 8) uniform texture2D heightPicture;
layout(set = 1, binding = 0) uniform sampler colorWrap;
layout(set = 1, binding = 1) uniform sampler glowWrap;
layout(set = 1, binding = 2) uniform sampler shadowWrap;
layout(set = 1, binding = 3) uniform sampler normalWrap;
layout(set = 1, binding = 4) uniform sampler surfaceWrap;
layout(set = 1, binding = 5) uniform sampler maskWrap;
layout(location = 7) flat in vec2 part;
layout(location = 0) out vec4 outColor;

#include "lit_surface.glsl"
#include "step_blend.glsl"

float edgeShare(float value) { return clamp((value - cut) / max(fwidth(value), 0.0001) + 0.5, 0.0, 1.0); }

vec4 dirtSeen() {
    ivec2 size = textureSize(sampler2D(dirtPicture, colorWrap), 0);
    return textureGrad(sampler2D(dirtPicture, colorWrap), kept(dirtAt.xy, size, (marks & DIRT_CLAMPS) != 0u),
                       dFdx(dirtAt.xy), dFdy(dirtAt.xy));
}

float shownOf(float alpha, float cornerAlpha) {
    if ((marks & HAS_HEIGHT) == 0u) {
        return covered(alpha, cornerAlpha);
    }
    ivec2 size = textureSize(sampler2D(heightPicture, colorWrap), 0);
    vec4 height = textureGrad(sampler2D(heightPicture, colorWrap), kept(heightAt, size, (marks & HEIGHT_CLAMPS) != 0u),
                              dFdx(heightAt), dFdy(heightAt));
    float shown = covered(height[(marks >> HEIGHT_CHANNEL_SHIFT) & 3u], cornerAlpha);
    return (marks & HEIGHT_USES_ALPHA) != 0u ? shown * alpha : shown;
}

void main() {
    vec4 color = clamp(corner, 0.0, 1.0);
    vec4 surface = texture(sampler2D(colorPicture, colorWrap), uv);
    if (cutsByEdge()) {
        surface.a = edgeShare(surface.a);
    }
    surface = vec4(surface.rgb * color.rgb, shownOf(surface.a, color.a));
    int samples = stepSamples(part);
    if (cutsByShare()) {
        float facing = abs(dot(normalize(normal), normalize(eye.xyz - world)));
        samples &= leafSamples(leafShare(surface.a, facing, isShrunk(uv, textureSize(sampler2D(colorPicture, colorWrap), 0))), uv);
    }
    gl_SampleMask[0] = samples;
    if ((!cutsByShare() && !cutsByEdge() && surface.a < cut) || samples == 0) {
        discard;
    }
    Seen seen = seenFrom(normal);
    vec3 leaning = texture(sampler2D(normalPicture, normalWrap), uv).xyz;
    if ((marks & HAS_NORMALS) != 0u) {
        vec3 bump = bumpOf(leaning.xy);
        seen.n = bumped(seen.n, world, uv, bump);
    }
    if (kind == WATER && seen.n.y > 0.7) {
        seen.n = rippled();
    }
    vec3 albedo = pow(surface.rgb, vec3(2.2));
    vec4 look = texture(sampler2D(surfacePicture, surfaceWrap), uv);
    albedo *= mix(vec3(1.0), palette, texture(sampler2D(maskPicture, maskWrap), uv).a);
    albedo = recolored(albedo, own, look.a);
    if ((marks & HAS_DIRT) != 0u) {
        albedo = dirtied(albedo, dirtSeen(), dirtAt.z);
    }
    Coat coat = Coat(albedo, faded(surface.a), widened(look.g * rough, leaning), look.b * metal, look.r, (marks & HAS_SURFACE) != 0u);
    vec3 glowing = glow * pow(texture(sampler2D(glowPicture, glowWrap), uv).rgb, vec3(2.2));
    outColor = litSurface(seen, coat, glowing, tint);
}
