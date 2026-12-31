#version 450
#extension GL_GOOGLE_include_directive : require
#include "place_corner.glsl"

layout(location = 7) in vec4 row0;
layout(location = 8) in vec4 row1;
layout(location = 9) in vec4 row2;
layout(location = 10) in vec4 tint;
layout(location = 11) in vec4 own;

void main() {
    stand(row0, row1, row2);
    outTint = tint;
    outOwn = ownColorOf(own);
    outPalette = paletteColor(paletteRowOf(own));
}
