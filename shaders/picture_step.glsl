bool isShrunk(vec2 at, ivec2 size) {
    vec2 across = dFdx(at) * vec2(size);
    vec2 down = dFdy(at) * vec2(size);
    return max(dot(across, across), dot(down, down)) > 1.0;
}
