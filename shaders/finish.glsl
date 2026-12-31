#include "tone_curve.glsl"

layout(set = 0, binding = 0) uniform texture2D picture;
layout(set = 1, binding = 0) uniform sampler pictureWrap;

layout(push_constant) uniform Finish {
    vec4 area;
    vec2 stride;
    vec2 texel;
    float amount;
    float vignette;
    float exposure;
    uint isFirst;
};

vec2 here() { return area.xy + gl_FragCoord.xy * stride; }

vec3 taken(vec2 at) {
    vec2 inside = clamp(at, area.xy + texel * 0.5, area.zw - texel * 0.5);
    return texture(sampler2D(picture, pictureWrap), inside).rgb;
}
