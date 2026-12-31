#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "sky_light.glsl"

layout(location = 0) in vec3 world;

layout(set = 0, binding = 0) uniform texture2D shadowPicture;
layout(set = 1, binding = 0) uniform sampler shadowWrap;
layout(location = 0) out vec4 outColor;

#include "shine.glsl"
#include "light_arriving.glsl"
#include "water_light.glsl"

void main() {
    vec3 toEye = eye.xyz - world;
    float range = length(toEye);
    outColor = vec4(toScreen(throughAir(deepLight(waterAt(world.xz)), toEye / range, range)),
                    toLight.w > 0.0 ? -NO_FLOOR : 1.0);
}
