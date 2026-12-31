#version 450
#extension GL_GOOGLE_include_directive : require
#include "finish.glsl"

layout(location = 0) out vec4 outColor;

void main() {
    vec3 total = vec3(0.0);
    for (int corner = 0; corner < 4; ++corner) {
        vec2 offset = vec2(corner & 1, corner >> 1) * 0.5 - 0.25;
        total += taken(here() + offset * stride);
    }
    float seen = dot(total * 0.25, vec3(0.2126, 0.7152, 0.0722)) / exposure;
    outColor = vec4(log2(max(seen, 1e-6)), 0.0, 0.0, 1.0);
}
