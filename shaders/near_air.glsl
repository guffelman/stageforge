const int WAYS_WIDE = 32;
const int WAYS_HIGH = 33;
const int WAYS_FIRST = 20;

bool hasNearAir() { return forward.w > 0.0; }

float nearWord(int at) { return uintBitsToFloat(cells[int(forward.w) + at]); }

vec4 nearTone(int at) {
    return vec4(nearWord(at * 4), nearWord(at * 4 + 1), nearWord(at * 4 + 2), nearWord(at * 4 + 3));
}

vec2 wayAt(ivec2 cell) {
    int at = WAYS_FIRST + (cell.y * WAYS_WIDE + cell.x) * 2;
    return vec2(nearWord(at), nearWord(at + 1));
}

vec2 wayThrough(float rise, float share) {
    vec2 at = vec2(sqrt(clamp(share, 0.0, 1.0)), sign(rise) * sqrt(abs(rise)) * 0.5 + 0.5);
    at *= vec2(WAYS_WIDE - 1, WAYS_HIGH - 1);
    ivec2 low = min(ivec2(at), ivec2(WAYS_WIDE - 2, WAYS_HIGH - 2));
    vec2 part = at - vec2(low);
    return mix(mix(wayAt(low), wayAt(low + ivec2(1, 0)), part.x),
               mix(wayAt(low + ivec2(0, 1)), wayAt(low + ivec2(1, 1)), part.x), part.y);
}

float thinGlow(float cosine) { return 3.0 / (16.0 * PI) * (1.0 + cosine * cosine); }

float hazeGlow(float cosine, float g) {
    float spread = max(1.0 + g * g - 2.0 * g * cosine, 1e-4);
    return 3.0 / (8.0 * PI) * (1.0 - g * g) * (1.0 + cosine * cosine) / ((2.0 + g * g) * spread * sqrt(spread));
}

vec3 throughNear(vec3 lit, vec3 direction, float meters) {
    vec4 thin = nearTone(0);
    vec4 haze = nearTone(1);
    vec3 sun = nearTone(3).rgb;
    vec3 again = nearTone(4).rgb;
    vec2 way = wayThrough(direction.y, meters / thin.w);
    float cosine = clamp(dot(direction, toSun.xyz), -1.0, 1.0);
    vec3 sent = thin.rgb * way.x * (thinGlow(cosine) * sun + again) +
                nearTone(2).rgb * way.y * (hazeGlow(cosine, haze.w) * sun + again);
    vec3 lost = max(thin.rgb * way.x + haze.rgb * way.y, vec3(1e-6));
    vec3 left = exp(-lost);
    return lit * left + sent * (1.0 - left) / lost;
}
