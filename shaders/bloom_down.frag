#version 450
#extension GL_GOOGLE_include_directive : require
#include "finish.glsl"

layout(location = 0) out vec4 outColor;

vec3 total = vec3(0.0);
float weights = 0.0;

void add(vec2 offset, float weight) {
    vec3 color = taken(here() + offset * texel);
    if (isFirst != 0u) {
        weight *= 1.0 - brightest(color);
        color = unsqueezed(color);
    }
    total += color * weight;
    weights += weight;
}

void main() {
    add(vec2(0.0), 0.125);
    for (int y = -1; y <= 1; y += 2) {
        for (int x = -1; x <= 1; x += 2) {
            add(vec2(x, y), 0.125);
            add(vec2(x, y) * 2.0, 0.03125);
        }
        add(vec2(0.0, y) * 2.0, 0.0625);
        add(vec2(y, 0.0) * 2.0, 0.0625);
    }
    outColor = vec4(total / max(weights, 1e-6), 1.0);
}
