#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "sky_light.glsl"

layout(location = 0) in vec3 ray;
layout(location = 0) out vec4 outColor;

const float SKY_METERS = 9000.0;

float cover(vec2 at) {
    float total = 0.0;
    float share = 0.5;
    for (int octave = 0; octave < 5; ++octave) {
        total += noise(at) * share;
        at = at * 2.03 + 17.0;
        share *= 0.5;
    }
    return total;
}

void main() {
    vec3 direction = normalize(ray);
    vec3 sky = skyLight(direction);
    float disc = smoothstep(0.99985, 0.99992, dot(direction, toLight.xyz));
    sky += disc * (light.rgb * 40.0);
    if (weather.z > 0.0 && direction.y > 0.0) {
        vec2 at = vec2(atan(direction.z, direction.x) * 160.0, direction.y * 320.0);
        vec2 cell = floor(at);
        float spot = length(fract(at) - 0.5);
        float bright = step(0.994, hash(cell)) * smoothstep(0.35, 0.0, spot);
        sky += bright * weather.z * 9.0 * smoothstep(0.0, 0.3, direction.y);
    }
    if (weather.x > 0.0 && direction.y > 0.01) {
        vec2 at = direction.xz / (direction.y + 0.12) * 1.6 + fog.w * 0.7;
        float thick = smoothstep(1.0 - weather.x, 1.35 - weather.x * 0.9, cover(at) + 0.12);
        vec3 lit = horizon.rgb * 0.75 + light.rgb * 0.06 * (0.4 + 0.6 * toLight.y);
        sky = mix(sky, lit * mix(1.0, 0.55, thick * weather.x), thick * smoothstep(0.01, 0.2, direction.y));
    }
    float height = eye.y / UNITS_PER_METER;
    float haze = 1.0 - clearThroughFog(height, height + direction.y * SKY_METERS, SKY_METERS);
    sky = mix(sky, skyLight(vec3(direction.x, 0.02, direction.z)), haze);
    outColor = vec4(toScreen(sky), toLight.w > 0.0 ? 0.0 : 1.0);
}
