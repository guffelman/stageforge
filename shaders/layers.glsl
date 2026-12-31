const uint HAS_COLOR = 1u;
const uint HAS_NORMAL = 2u;
const uint HAS_DETAIL = 4u;
const uint INVERTS_MASK = 8u;
const uint TINT_FOLLOWS_MASK = 16u;
const uint VERTEX_BY_BRIGHTNESS = 32u;
const uint PICTURE_BY_BRIGHTNESS = 64u;
const uint RISES = 128u;
const uint STEP_HAS_PICTURE = 256u;
const uint STEP_CLAMPS = 512u;
const uint STEP_INVERTS = 1024u;
const uint STEP_USES_ALPHA = 2048u;
const uint STEP_SET_SHIFT = 12u;

const uint IS_STACKED = 1u;
const uint HAS_WEIGHT = 2u;
const uint HAS_TINT = 4u;
const uint WEIGHT_CLAMPS = 16u;
const uint TINT_CLAMPS = 32u;
const uint INVERTS_WEIGHT = 128u;
const uint USES_LAYER_ALPHA = 256u;
const uint ANY_RISES = 512u;
const uint DROPS_CLEAR = 1024u;
const uint IS_STEPS = 2048u;

const uint NO_PICTURE = 255u;
uint slotIn(uint slots, uint at) { return (slots >> (8u * at)) & 255u; }

const float CLEAR_LAYER = 0.025;

struct LayerRule {
    vec4 place;
    vec4 tints;
    vec4 height;
    uvec4 marks;
    vec4 stepPlace;
    vec4 channels;
    vec4 weigh;
};

struct Rule {
    LayerRule layers[4];
    vec4 weightPlace;
    vec4 tintPlace;
    vec4 channels;
    vec4 weigh;
    uvec4 sets;
    uvec4 marks;
};

vec3 tintedBy(vec3 color, vec3 by, bool byBrightness) {
    return byBrightness ? by * brightness(color) : clamp(by * color, 0.0, 1.0);
}

vec3 tinted(LayerRule rule, vec3 color, float mask, vec4 vertex, vec3 tintColor, vec3 palette, bool hasTint) {
    uint marks = rule.marks.x;
    float shown = (marks & INVERTS_MASK) != 0u ? 1.0 - mask : mask;
    vec3 first = mix(color, tintedBy(color, vertex.rgb * rule.tints.x, (marks & VERTEX_BY_BRIGHTNESS) != 0u),
                     clamp(shown * rule.tints.y, 0.0, 1.0));
    vec3 result = first;
    if (hasTint && rule.tints.w > 0.0) {
        float amount = clamp(rule.tints.w * ((marks & TINT_FOLLOWS_MASK) != 0u ? mask : 1.0), 0.0, 1.0);
        vec3 painted =
            mix(first, tintedBy(first, tintColor * rule.tints.z, (marks & PICTURE_BY_BRIGHTNESS) != 0u), amount);
        result = mix(painted, first, vertex.a);
    }
    return result * mix(vec3(1.0), palette, rule.height.w * mask);
}

float remainder(vec4 from, uint last) {
    return clamp(1.0 - (last > 0u ? from.x : 0.0) - (last > 1u ? from.y : 0.0) - (last > 2u ? from.z : 0.0), 0.0, 1.0);
}

vec4 flatShares(Rule rule, vec4 pictured, vec4 own) {
    uint last = rule.sets.w - 1u;
    float ownShare = (rule.marks.x & HAS_WEIGHT) != 0u ? own.a : 1.0;
    vec4 shares = mix(pictured, own, ownShare);
    float rest = mix(remainder(pictured, last), remainder(own, last), ownShare);
    vec4 result = vec4(0.0);
    for (uint layer = 0u; layer < last; ++layer) {
        result[layer] = shares[layer];
    }
    result[last] = rest;
    return result;
}

vec4 raisedShares(Rule rule, vec4 flatShare, vec4 heights) {
    vec4 raised = vec4(0.0);
    for (uint layer = 0u; layer < rule.sets.w; ++layer) {
        vec4 height = rule.layers[layer].height;
        raised[layer] = clamp(max((heights[layer] - height.x) * height.y, 0.01) * flatShare[layer], 0.0, 1.0);
    }
    float highest = max(max(raised.x, raised.y), max(raised.z, raised.w));
    if (highest <= 0.0) {
        return flatShare;
    }
    for (uint layer = 0u; layer < rule.sets.w; ++layer) {
        raised[layer] = max(pow(raised[layer] / highest, rule.layers[layer].height.z) - 0.001, 0.0);
    }
    raised /= raised.x + raised.y + raised.z + raised.w;
    for (uint layer = 0u; layer < rule.sets.w; ++layer) {
        raised[layer] = (rule.layers[layer].marks.x & RISES) != 0u ? raised[layer] : 0.0;
    }
    float risen = raised.x + raised.y + raised.z + raised.w;
    return raised + (1.0 - risen) * flatShare;
}

float sharpened(float wide, float spread) { return clamp(wide / max(wide + spread * (1.0 - wide), 0.01), 0.0, 1.0); }

float stackedShare(Rule rule, vec4 pictured, vec4 own, float layerAlpha) {
    uint marks = rule.marks.x;
    float mask = dot(pictured, rule.channels);
    mask = (marks & INVERTS_WEIGHT) != 0u ? 1.0 - mask : mask;
    float wide = clamp(own.r * (1.0 + mask), 0.0, 1.0);
    float share = clamp(sharpened(wide, rule.weigh.x) * rule.weigh.y + rule.weigh.z, 0.0, 1.0);
    return (marks & USES_LAYER_ALPHA) != 0u ? share * layerAlpha : share;
}

float stepShare(LayerRule rule, vec4 pictured, float climbed) {
    float mask = dot(pictured, rule.channels);
    mask = (rule.marks.x & STEP_INVERTS) != 0u ? 1.0 - mask : mask;
    return sharpened(clamp(climbed * (1.0 + mask), 0.0, 1.0), rule.weigh.x);
}
