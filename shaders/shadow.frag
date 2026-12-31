#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "surface.glsl"
#include "picture_step.glsl"

layout(location = 0) in vec2 uv;
layout(location = 1) flat in vec2 part;
layout(set = 0, binding = 0) uniform texture2D colorPicture;
layout(set = 1, binding = 0) uniform sampler colorWrap;
layout(location = 0) out float outDepth;

void main() {
    if (!isInPart(part, stepNoise(gl_FragCoord.xy))) {
        discard;
    }
    float alpha = texture(sampler2D(colorPicture, colorWrap), uv).a;
    bool isOpen = cutsByShare() ? leafShare(alpha, 1.0, isShrunk(uv, textureSize(sampler2D(colorPicture, colorWrap), 0))) < leafNoise(gl_FragCoord.xy, uv) : alpha < cut;
    if (cut > 0.0 && isOpen) {
        discard;
    }
    outDepth = gl_FragCoord.z;
}
