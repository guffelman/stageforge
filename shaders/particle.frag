#version 450

layout(push_constant) uniform Draw {
    uint colorMode;
    uint plainAlpha;
};

layout(location = 0) in vec4 uvs;
layout(location = 1) in vec4 primary;
layout(location = 2) in vec4 secondary;

layout(set = 0, binding = 0) uniform texture2D image;
layout(set = 0, binding = 1) uniform texture2D cover;
layout(set = 1, binding = 0) uniform sampler wrapImage;
layout(set = 1, binding = 1) uniform sampler wrapCover;

layout(location = 0) out vec4 outColor;

vec3 mixColor(vec3 picture) {
    switch (colorMode) {
        case 0u: return picture;
        case 1u: return picture * primary.rgb;
        case 2u: return mix(primary.rgb, vec3(1.0), picture);
        case 3u: return mix(secondary.rgb, primary.rgb, picture);
        case 4u: return picture * primary.rgb + secondary.rgb;
        default: return primary.rgb;
    }
}

void main() {
    vec4 picture = texture(sampler2D(image, wrapImage), uvs.xy);
    vec4 color = vec4(mixColor(picture.rgb), plainAlpha != 0u ? primary.a : picture.a * primary.a);
    outColor = clamp(color, 0.0, 1.0) * texture(sampler2D(cover, wrapCover), uvs.zw);
}
