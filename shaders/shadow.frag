#version 450
#extension GL_GOOGLE_include_directive : require
#include "surface.glsl"

layout(location = 0) in vec2 uv;
layout(set = 0, binding = 0) uniform texture2D colorPicture;
layout(set = 1, binding = 0) uniform sampler colorWrap;
layout(location = 0) out float outDepth;

void main() {
    if (cut > 0.0 && texture(sampler2D(colorPicture, colorWrap), uv).a < cut) {
        discard;
    }
    outDepth = gl_FragCoord.z;
}
