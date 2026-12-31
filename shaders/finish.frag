#version 450
#extension GL_GOOGLE_include_directive : require
#include "finish.glsl"

layout(set = 0, binding = 1) uniform texture2D bloomPicture;
layout(set = 1, binding = 1) uniform sampler bloomWrap;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 color = unsqueezed(texelFetch(sampler2D(picture, pictureWrap), ivec2(gl_FragCoord.xy), 0).rgb);
    vec2 across = (gl_FragCoord.xy * stride - area.xy) / (area.zw - area.xy);
    if (amount > 0.0) {
        color = mix(color, texture(sampler2D(bloomPicture, bloomWrap), across).rgb, amount);
    }
    vec2 aside = across * 2.0 - 1.0;
    color *= 1.0 - vignette * smoothstep(0.2, 2.0, dot(aside, aside));
    outColor = vec4(toneCurve(color), 1.0);
}
