#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_corner.glsl"

layout(location = 7) in uint across;
layout(location = 8) in uint rise;
layout(location = 9) in uint shape;
layout(location = 10) in uint look;

layout(set = 3, binding = 1) uniform Patch {
    vec4 corner;
    vec4 span;
    vec4 reach;
};

float part(uint value, uint shift) { return float((value >> shift) & 0xFFu); }
float signedPart(uint value, uint shift) {
    float at = part(value, shift);
    return (at > 127.0 ? at - 256.0 : at) / 127.0;
}

float grownAt(float away, float rank) {
    float share = clamp((reach.z - away) / max(reach.z - reach.y, 1.0), 0.0, 1.0);
    return away < reach.x ? 0.0 : clamp((share * (1.0 + reach.w) - rank) / reach.w, 0.0, 1.0);
}

void main() {
    vec3 share = vec3(across & 0xFFFFu, across >> 16u, rise & 0xFFFFu) / 65535.0;
    vec3 foot = corner.xyz + share * span.xyz;
    float grown = grownAt(distance(foot, eye.xyz), float(rise >> 16u) / 65536.0);
    vec2 lean = vec2(signedPart(shape, 0u), signedPart(shape, 8u));
    vec3 up = normalize(vec3(lean.x, sqrt(max(1.0 - dot(lean, lean), 0.0)), lean.y));
    vec3 right = vec3(1.0 - up.x * up.x / (1.0 + up.y), -up.x, -up.x * up.z / (1.0 + up.y));
    vec3 ahead = vec3(right.z, -up.z, 1.0 - up.z * up.z / (1.0 + up.y));
    float turn = part(look, 24u) / 256.0 * 2.0 * PI;
    float wide = mix(corner.w, span.w, part(shape, 16u) / 255.0) * grown;
    float tall = mix(corner.w, span.w, part(shape, 24u) / 255.0) * grown;
    vec3 x = (cos(turn) * right - sin(turn) * ahead) * wide;
    vec3 y = up * tall;
    vec3 z = (sin(turn) * right + cos(turn) * ahead) * wide;
    stand(vec4(x.x, y.x, z.x, foot.x), vec4(x.y, y.y, z.y, foot.y), vec4(x.z, y.z, z.z, foot.z));
    outTint = vec4(0.0);
    outOwn = vec4(pow(vec3(part(look, 0u), part(look, 8u), part(look, 16u)) / 255.0, vec3(2.2)), 1.0);
    outPalette = paletteColor(0);
    if (grown <= 0.0) {
        gl_Position = vec4(0.0, 0.0, 0.0, 1.0);
    }
}
