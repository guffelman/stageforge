#include "tone_curve.glsl"

const float PI = 3.14159265;
const float UNITS_PER_METER = 100.0;

layout(set = 3, binding = 0) uniform PlaceFrame {
    mat4 viewProjection;
    mat4 shadowProjection;
    vec4 right;
    vec4 up;
    vec4 forward;
    vec4 eye;
    vec4 toSun;
    vec4 toLight;
    vec4 light;
    vec4 zenith;
    vec4 horizon;
    vec4 above;
    vec4 below;
    vec4 fog;
    vec4 weather;
    vec4 grid;
};

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float noise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(cell), hash(cell + vec2(1.0, 0.0)), f.x),
               mix(hash(cell + vec2(0.0, 1.0)), hash(cell + vec2(1.0, 1.0)), f.x), f.y);
}

float fogBelow(float height) {
    float over = height - fog.y;
    return over < 0.0 ? over : fog.z * (1.0 - exp(-over / fog.z));
}

float clearThroughFog(float from, float to, float meters) {
    float rise = to - from;
    float share = abs(rise) < 0.01 ? exp(-max(from - fog.y, 0.0) / fog.z)
                                   : (fogBelow(to) - fogBelow(from)) / rise;
    return exp(-fog.x * share * meters);
}

float nearness(vec3 at) { return UNITS_PER_METER / max(dot(at - eye.xyz, forward.xyz), 0.0001); }

vec3 toScreen(vec3 color) {
    vec3 seen = color * eye.w;
    return toLight.w > 0.0 ? squeezed(seen) : toneCurve(seen);
}

vec3 toScreen(vec3 color, vec4 tint) {
    if (toLight.w > 0.0 && tint.a > 0.0) {
        return squeezed(beforeToneCurve(mix(toneCurve(color * eye.w), tint.rgb, tint.a)));
    }
    return mix(toScreen(color), tint.rgb, tint.a);
}
