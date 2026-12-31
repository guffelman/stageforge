const uint DECAL = 1u;
const uint GLASS = 2u;
const uint WATER = 3u;
const uint LEAF = 4u;

const uint IS_STRAND = 1u;
const uint HAS_NORMALS = 2u;
const uint HAS_SURFACE = 4u;
const uint HAS_PALETTE = 8u;
const uint FADES_BY_CORNER = 16u;
const uint CHANNEL_SHIFT = 5u;
const uint IS_SOLID = 128u;
const uint HAS_DIRT = 256u;
const uint DIRT_OVERLAYS = 512u;
const uint DIRT_BY_SECOND = 1024u;
const uint DIRT_CLAMPS = 2048u;
const uint DIRT_SET_SHIFT = 12u;
const uint LEAF_WHOLE_WHEN_SMALL = 1u << 14;
const uint HAS_HEIGHT = 1u << 15;
const uint HEIGHT_USES_ALPHA = 1u << 16;
const uint HEIGHT_CLAMPS = 1u << 17;
const uint HEIGHT_CHANNEL_SHIFT = 18u;
const uint HEIGHT_SET_SHIFT = 20u;

const uint RULE_WORDS = 136u;

layout(push_constant) uniform Surface {
    vec3 glow;
    float cut;
    float rough;
    float metal;
    uint kind;
    uint marks;
    float strength;
    float power;
    uint ruleIndex;
    float recolorAmount;
    float recolorScale;
    float recolorMasked;
    vec2 arriving;
    vec2 leaving;
    float steepness;
    float leafLowest;
    float leafStrength;
    float leafEdge;
    float leafEdgePower;
    float recolorBrightest;
    vec4 dirtPlace;
    float dirtStrength;
    float dirtSlope;
    float dirtBase;
};

uint dirtSet() { return (marks >> DIRT_SET_SHIFT) & 3u; }

float passed(vec2 band, float away) { return clamp((away - band.x) / (band.y - band.x), 0.0, 1.0); }
vec2 stepPart(float away) { return vec2(passed(leaving, away), passed(arriving, away)); }
bool isInPart(vec2 part, float share) { return share >= part.x && share < part.y; }
float stepNoise(vec2 pixel) { return fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))) + right.w); }

bool cutsByShare() { return kind == LEAF && cut > 0.0; }
bool cutsByEdge() { return kind == DECAL && cut > 0.0; }

float leafShare(float alpha, float facing, bool isShrunk) {
    float lowest = min(leafLowest, leafEdge + 1.0 - pow(clamp(facing, 0.0001, 1.0), leafEdgePower));
    if ((marks & LEAF_WHOLE_WHEN_SMALL) != 0u) {
        return isShrunk ? step(lowest, alpha) : min(alpha * leafStrength, 1.0);
    }
    return alpha < lowest ? 0.0 : alpha * leafStrength;
}

const float LEAF_PATCHES = 64.0;
float leafNoise(vec2 pixel, vec2 uv) { return fract(stepNoise(pixel + 47.0) + hash(floor(uv * LEAF_PATCHES))); }

float brightness(vec3 color) { return dot(color, vec3(0.2125, 0.7154, 0.0721)); }

int paletteRowOf(vec4 look) { return int(max(look.w - 1.0, 0.0)); }
vec4 ownColorOf(vec4 look) { return vec4(look.rgb, fract(max(look.w - 1.0, 0.0)) * 2.0); }

vec3 recolored(vec3 color, vec4 own, float mask) {
    float share = recolorAmount * own.a * (1.0 - recolorMasked * (1.0 - mask));
    return mix(color, min(brightness(color) * recolorScale, recolorBrightest) * own.rgb, share);
}

vec2 kept(vec2 uv, ivec2 size, bool clamps) {
    vec2 edge = 0.5 / vec2(size);
    return clamps ? clamp(uv, edge, 1.0 - edge) : uv;
}

vec3 dirtied(vec3 color, vec4 picture, float corner) {
    vec3 dirt = pow(picture.rgb, vec3(2.2));
    float share = dirtStrength * clamp(picture.a * corner * dirtSlope + dirtBase, 0.0, 1.0);
    if ((marks & DIRT_OVERLAYS) != 0u) {
        vec3 base = mix(color, vec3(brightness(color)), share);
        dirt = mix(1.0 - 2.0 * (1.0 - dirt) * (1.0 - base), 2.0 * dirt * base, lessThan(dirt, vec3(0.5)));
    }
    return mix(color, dirt, share);
}

float covered(float picture, float corner) {
    if (steepness <= 0.0) {
        return picture * corner;
    }
    float height = clamp(picture, 0.0001, 0.9999);
    vec2 parts = vec2(height * corner, (1.0 - height) * (1.0 - corner));
    parts = pow(parts / max(parts.x, parts.y), vec2(steepness));
    return parts.x / (parts.x + parts.y);
}

float faded(float alpha) {
    return strength == 1.0 && power == 1.0 ? alpha : clamp(strength * pow(alpha, power), 0.0, 1.0);
}
