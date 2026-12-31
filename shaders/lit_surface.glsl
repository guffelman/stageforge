#include "light_arriving.glsl"
#include "water_light.glsl"

struct Seen {
    vec3 n;
    vec3 toEye;
    float range;
};

struct Coat {
    vec3 albedo;
    float alpha;
    float rough;
    float metal;
    float clear;
    bool isMapped;
};

Seen seenFrom(vec3 normal) {
    vec3 toEye = eye.xyz - world;
    float range = length(toEye);
    toEye /= max(range, 0.001);
    vec3 n = normalize(normal);
    return Seen(!gl_FrontFacing || dot(n, toEye) >= 0.0 ? n : -n, toEye, range);
}

struct Leaf {
    float front;
    float through;
};

Leaf leafLight(float clear, vec3 n, vec3 toEye) {
    if (kind != LEAF || clear <= 0.0) {
        return Leaf(1.0, 0.0);
    }
    float near = min(2.0 * clear, 1.0);
    float straight = clamp(2.0 * clear - 1.0, 0.0, 1.0);
    float kept = exp2((near * near * 0.0914 - 0.0962) / max(0.2 * clear, 1e-4));
    float passed = 0.25 * kept * (kept * kept + 3.0) * (1.0 - 0.8283 * straight);
    float lean = 0.9 * straight;
    float beam = (1.0 - lean * lean) / pow(1.0 + lean * lean + 2.0 * lean * dot(toEye, toLight.xyz), 1.5);
    float behind = max(-dot(n, toLight.xyz), 0.0);
    float edges = (1.0 - 0.5 * grazing(behind)) * (1.0 - 0.5 * grazing(max(dot(n, toEye), 0.0)));
    return Leaf(1.0 - 0.6 * near, passed * edges * (2.0 + beam) / 3.0 * behind);
}

vec4 litSurface(Seen seen, Coat coat, vec3 glowing, vec4 tint) {
    vec3 n = seen.n;
    vec3 toEye = seen.toEye;
    bool isGlass = kind == GLASS;
    bool isWater = kind == WATER;
    Water water = below.w > 0.0 ? waterAt(world.xz) : Water(DRY, coat.albedo, vec3(0.0), 0.0);
    bool isDrowned = !isWater && depthIn(water, world) > 0.0;
    vec3 albedo = isWater ? water.deep : coat.albedo;
    bool shines = coat.isMapped || isGlass || isWater;
    Shiny s = Shiny(n, toEye, vec3(isDrowned ? DROWNED_STRAIGHT : CLEAR_STRAIGHT), isWater ? WATER_ROUGH : GLASS_ROUGH);
    if (coat.isMapped) {
        s.rough = smoothed(clamp(coat.rough, 0.045, 1.0), n);
        float metallic = clamp(coat.metal, 0.0, 1.0);
        s.straight = mix(s.straight, albedo, metallic);
        albedo *= 1.0 - metallic;
    }

    float wet = weather.y * smoothstep(0.5, 0.95, n.y);
    albedo *= 1.0 - 0.45 * wet;
    float facing = max(dot(n, toLight.xyz), 0.0);
    Leaf leaf = leafLight(coat.clear, n, toEye);
    float open = facing > 0.0 ? lightReaching(n) : leaf.through > 0.0 ? lightReaching(-n) : 0.0;
    vec3 around = mix(below.rgb, above.rgb, n.y * 0.5 + 0.5);
    Light lamps = lampLight(s, shines);
    vec3 lit = albedo * (around + (light.rgb * (facing * leaf.front + leaf.through) * open + lamps.soft) / PI);
    vec3 shine = vec3(0.0);
    if (shines) {
        shine = shineAround(s) + lamps.shine + light.rgb * open * shineFrom(s, toLight.xyz);
    }
    float alpha = coat.alpha;
    if (isGlass) {
        float mirrored = CLEAR_STRAIGHT + (1.0 - CLEAR_STRAIGHT) * grazing(max(dot(n, toEye), 0.0));
        alpha = max(1.0 - (1.0 - mirrored) * (1.0 - alpha), 0.001);
        lit = lit * (coat.alpha / alpha) + shine / alpha;
    } else {
        lit += shine;
    }
    if (wet > 0.0) {
        float edge = pow(1.0 - max(dot(n, toEye), 0.0), 5.0);
        lit = mix(lit, skyLight(reflect(-toEye, n)), wet * (0.04 + 0.7 * edge));
    }
    lit += glowing;

    if (!isWater) {
        lit = throughWater(lit, water, world, toEye);
    }
    lit = throughAir(lit, toEye, seen.range);
    if (toLight.w > 0.0 && (marks & IS_SOLID) != 0u) {
        alpha = isDrowned ? -depthIn(water, world) : nearness(world);
    }
    return vec4(toScreen(lit, tint), isGlass ? max(alpha, tint.a) : alpha);
}
