const int WAVE_SIZES = 7;
const float LONGEST_WAVE = 22.0;
const float NEXT_WAVE = 0.6;
const float WIND_TURN = 0.7;
const float WIND_SPREAD = 1.2;
const float SHORE_FOAM = 0.2;
const float BREAKER_DEPTH = 0.4;
const float BREAKER_WIDTH = 0.1;
const float FOAM_WHITE = 0.6;
const float FOAM_DEEPEST = 0.7;
const float FOAM_HOLES = 0.64;
const float LONGEST_LACE = 2.0;
const float MIDDLE_LACE = 0.6;
const float FOAM_WIDTH = 3.0;
const float SHORE_STEP = 3.0;
const float OPEN_SEA = 0.005;

struct Waves {
    vec3 n;
    float rough;
};

vec2 placeOnWater(vec3 at) {
    return (at.xz - dome[WATER_FIRST + WATER_LEVELS - 1].xy) / UNITS_PER_METER;
}

Waves wavesOn(vec2 spot, float leaning) {
    float pixel = max(length(dFdx(spot)), length(dFdy(spot)));
    float each = leaning / float(2 * WAVE_SIZES);
    vec2 slope = vec2(0.0);
    float unseen = 0.0;
    float size = LONGEST_WAVE;
    for (int at = 0; at < WAVE_SIZES; ++at) {
        float kept = 1.0 - smoothstep(0.1, 0.3, pixel / size);
        if (kept > 0.0) {
            for (int side = 0; side < 2; ++side) {
                float turn = WIND_TURN + (hash(vec2(at, side)) - 0.5) * WIND_SPREAD;
                vec2 along = vec2(cos(turn), sin(turn));
                vec2 own = vec2(1.0, -1.0) * float(at + WAVE_SIZES * side) * 7.3;
                float phase = dot(spot, along) * 2.0 * PI / size + 8.0 * noise(spot * 0.8 / size + own);
                float high = 2.0 * noise(spot * 0.23 / size - own);
                slope += along * (cos(phase) * high * sqrt(2.0 * each) * kept);
            }
        }
        unseen += 2.0 * each * (1.0 - kept * kept);
        size *= NEXT_WAVE;
    }
    float own = WATER_ROUGH * WATER_ROUGH * WATER_ROUGH * WATER_ROUGH;
    return Waves(normalize(vec3(-slope.x, 1.0, -slope.y)), sqrt(sqrt(own + unseen)));
}

float shoreSlope(vec3 at) {
    vec2 aside = vec2(SHORE_STEP * UNITS_PER_METER, 0.0);
    vec2 rise = vec2(depthBelow(at + aside.xyy) - depthBelow(at - aside.xyy),
                     depthBelow(at + aside.yyx) - depthBelow(at - aside.yyx));
    return length(rise) / (2.0 * SHORE_STEP);
}

float foamLace(vec2 spot, float pixel) {
    float lace = 0.0;
    float size = LONGEST_LACE;
    float share = 0.5;
    for (int at = 0; at < 4; ++at) {
        float ridge = 1.0 - abs(2.0 * noise(spot / size + float(at) * 5.1) - 1.0);
        lace += share * mix(ridge, MIDDLE_LACE, smoothstep(0.3, 0.8, pixel / size));
        size *= 0.4;
        share *= at < 2 ? 0.5 : 1.0;
    }
    return lace;
}

float foamOn(vec3 place, vec2 spot, float leaning) {
    float pixel = max(length(dFdx(spot)), length(dFdy(spot)));
    float coarse = smoothstep(0.5, 1.0, pixel / FOAM_WIDTH);
    if (leaning < OPEN_SEA || coarse >= 1.0) {
        return 0.0;
    }
    float depth = depthBelow(place);
    if (depth > FOAM_DEEPEST) {
        return 0.0;
    }
    float steep = smoothstep(0.01, 0.03, shoreSlope(place));
    float at = depth + 0.3 * (noise(spot * 0.08) - 0.5);
    float shore = 1.0 - smoothstep(0.0, SHORE_FOAM, at);
    float breaker = (1.0 - smoothstep(0.0, BREAKER_WIDTH, abs(at - BREAKER_DEPTH))) *
                    smoothstep(0.45, 0.6, noise(spot * 0.05 + 17.0));
    float edge = mix(1.0, FOAM_HOLES, max(shore, breaker) * steep);
    return smoothstep(edge, edge + 0.15, foamLace(spot, pixel)) * (1.0 - coarse);
}
