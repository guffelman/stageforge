const int WATER_FIRST = DOME_WIDE * DOME_HIGH;
const int WATER_LEVELS = 5;
const int WATER_SIDE = 256;
const float WATER_FAINTEST = 0.02;
const float WATER_BENDS = 1.33;
const float SOLID_BENDS = 1.5;
const float DROWNED_STRAIGHT = pow((SOLID_BENDS - WATER_BENDS) / (SOLID_BENDS + WATER_BENDS), 2.0);
const float DRY = -1e9;
const float NO_FLOOR = 1000.0;

struct Water {
    float height;
    vec3 deep;
    vec3 clearDepth;
    float leaning;
};

vec3 unpacked(float value) {
    uint whole = uint(value);
    return vec3((whole >> 16u) & 255u, (whole >> 8u) & 255u, whole & 255u);
}

Water waterFrom(vec4 cell) {
    vec3 clear = unpacked(cell.z);
    return Water(cell.x, pow(unpacked(cell.y) / 255.0, vec3(2.2)),
                 mix(vec3(0.0), exp2(clear / 16.0 - 6.0), greaterThan(clear, vec3(0.0))), cell.w);
}

Water waterAt(vec2 at) {
    int first = WATER_FIRST + WATER_LEVELS + 1;
    for (int level = 0; level < WATER_LEVELS; ++level) {
        vec4 place = dome[WATER_FIRST + level];
        ivec2 cell = ivec2(floor((at - place.xy) / place.z));
        if (all(greaterThanEqual(cell, ivec2(0))) && all(lessThan(cell, ivec2(WATER_SIDE)))) {
            return waterFrom(dome[first + (level * WATER_SIDE + cell.y) * WATER_SIDE + cell.x]);
        }
    }
    return waterFrom(dome[WATER_FIRST + WATER_LEVELS]);
}

vec3 deepLight(Water water) { return water.deep * (above.rgb + light.rgb * max(toLight.y, 0.0) / PI); }

float depthIn(Water water, vec3 at) { return max(water.height - at.y, 0.0) / UNITS_PER_METER; }

vec3 throughWater(vec3 lit, Water water, vec3 at, vec3 toEye) {
    float depth = depthIn(water, at);
    if (depth <= 0.0 || eye.y <= water.height) {
        return lit;
    }
    float bent = sqrt(1.0 - (1.0 - toEye.y * toEye.y) / (WATER_BENDS * WATER_BENDS));
    float path = depth / bent + depth / max(toLight.y, 0.0001);
    vec3 seen = exp(-path / max(water.clearDepth, vec3(0.0001)));
    seen = max(seen - WATER_FAINTEST, 0.0) / (1.0 - WATER_FAINTEST);
    return mix(deepLight(water), lit, seen);
}
