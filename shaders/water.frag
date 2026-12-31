#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_light.glsl"
#include "sky_light.glsl"

layout(location = 0) in vec3 world;

layout(set = 0, binding = 0) uniform texture2D shadowPicture;
layout(set = 1, binding = 0) uniform sampler shadowWrap;
layout(set = 0, binding = 1) uniform texture2D behindPicture;
layout(set = 1, binding = 1) uniform sampler behindWrap;
layout(location = 0) out vec4 outColor;

#include "shine.glsl"
#include "light_arriving.glsl"
#include "water_light.glsl"
#include "water_mirror.glsl"
#include "water_waves.glsl"

const float WATER_STRAIGHT = 0.02;

void main() {
    vec3 toEye = eye.xyz - world;
    float range = length(toEye);
    toEye /= range;
    Water water = waterAt(world.xz);
    vec2 spot = placeOnWater(world);
    Waves waves = wavesOn(spot, water.leaning);
    vec3 n = waves.n;
    Shiny s = Shiny(n, toEye, vec3(WATER_STRAIGHT), waves.rough);
    vec3 sun = light.rgb * lightReaching(vec3(0.0, 1.0, 0.0));
    vec3 deep = deepLight(water);
    float mirrored = WATER_STRAIGHT + (1.0 - WATER_STRAIGHT) * grazing(max(dot(n, toEye), 0.0));
    vec3 shine = mirroredLight(reflect(-toEye, n), s.rough) * shineShare(s) + lampLight(s, true).shine +
                 sun * shineFrom(s, toLight.xyz);
    vec3 without = toScreen(throughAir(deep, toEye, range));
    vec3 seen = toScreen(throughAir(deep * (1.0 - mirrored) + shine, toEye, range));
    vec3 needed = (seen - without) / max(1.0 - without, vec3(0.001));
    float alpha = clamp(max(mirrored, max(needed.r, max(needed.g, needed.b))), 0.001, 1.0);
    vec3 surface = max(seen - (1.0 - alpha) * without, 0.0);
    float foam = foamOn(world, spot, water.leaning);
    vec3 white = FOAM_WHITE * (above.rgb + sun * max(toLight.y, 0.0) / PI);
    float covered = 1.0 - (1.0 - alpha) * (1.0 - foam);
    outColor = vec4(mix(surface, toScreen(throughAir(white, toEye, range)), foam) / covered, covered);
}
