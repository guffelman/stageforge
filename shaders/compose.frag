#version 450

layout(set = 0, binding = 0) uniform texture2D picture;
layout(set = 0, binding = 1) uniform texture2D marks;
layout(set = 0, binding = 2) uniform texture2D seenMarks;
layout(set = 1, binding = 0) uniform sampler pictureWrap;
layout(set = 1, binding = 1) uniform sampler marksWrap;
layout(set = 1, binding = 2) uniform sampler seenWrap;

layout(push_constant) uniform Compose {
    vec4 area;
    vec2 texel;
    float weight;
    uint hasMarks;
};

layout(location = 0) out vec4 outColor;

float seenShare(vec2 at) {
    float most = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            most = max(most, texture(sampler2D(seenMarks, seenWrap), at + vec2(x, y) * texel).a);
        }
    }
    return min(most * 2.0, 1.0);
}

void main() {
    vec2 at = (gl_FragCoord.xy - area.xy) / area.zw;
    vec3 color = texture(sampler2D(picture, pictureWrap), at).rgb;
    if (hasMarks != 0u) {
        vec4 mark = texelFetch(sampler2D(marks, marksWrap), ivec2(gl_FragCoord.xy), 0);
        if (mark.a > 0.0) {
            float share = seenShare(at);
            color = color * (1.0 - mark.a * share) + mark.rgb * share;
        }
    }
    outColor = vec4(color, weight);
}
