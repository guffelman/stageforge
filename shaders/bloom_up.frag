#version 450
#extension GL_GOOGLE_include_directive : require
#include "finish.glsl"

layout(location = 0) out vec4 outColor;

void main() {
    vec3 total = vec3(0.0);
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            total += taken(here() + vec2(x, y) * texel) * float((2 - abs(x)) * (2 - abs(y)));
        }
    }
    outColor = vec4(total / 16.0, amount);
}
