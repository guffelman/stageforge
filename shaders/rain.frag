#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"

layout(location = 0) in vec3 ray;
layout(location = 0) out vec4 outColor;

void main() {
    vec3 direction = normalize(ray);
    float around = atan(direction.z, direction.x);
    float rise = direction.y / max(length(direction.xz), 0.2);
    float drops = 0.0;
    for (int layer = 0; layer < 3; ++layer) {
        float depth = float(layer) + 1.0;
        vec2 at = vec2(around * 45.0 * depth, rise * 1.4 * depth + toSun.w * (3.2 - 0.5 * depth));
        at.y += hash(vec2(floor(at.x), depth)) * 13.0;
        vec2 cell = floor(at);
        float isDrop = step(1.0 - 0.55 * weather.y, hash(cell + depth * 31.0));
        vec2 inside = fract(at) - 0.5;
        drops += isDrop * smoothstep(0.09, 0.0, abs(inside.x)) * smoothstep(0.42, 0.1, abs(inside.y)) / depth;
    }
    outColor = vec4(toneCurve((above.rgb * 1.6 + 0.4) * eye.w), clamp(drops * 0.28, 0.0, 0.4));
}
