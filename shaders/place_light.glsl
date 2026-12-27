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

vec3 skyLight(vec3 direction) {
    float rise = clamp(direction.y, 0.0, 1.0);
    vec3 sky = mix(horizon.rgb, zenith.rgb, 1.0 - pow(1.0 - rise, 4.0));
    float near = max(dot(direction, toLight.xyz), 0.0);
    return sky + light.rgb * (0.012 * pow(near, 12.0) + 0.05 * pow(near, 180.0));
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

vec3 toScreen(vec3 color) {
    vec3 x = color * eye.w;
    x = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    x = clamp(x, 0.0, 1.0);
    return mix(12.92 * x, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, x));
}
