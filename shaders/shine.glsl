struct Shiny {
    vec3 n;
    vec3 toEye;
    vec3 straight;
    float rough;
};

vec3 bumpOf(vec2 seen) {
    vec2 lean = seen * 2.0 - 1.0;
    return vec3(lean, sqrt(max(1.0 - dot(lean, lean), 0.0)));
}

vec3 bumped(vec3 n, vec3 at, vec2 uv, vec3 bump) {
    vec3 right = dFdx(at);
    vec3 down = dFdy(at);
    vec2 uvRight = dFdx(uv);
    vec2 uvDown = dFdy(uv);
    vec3 a = cross(down, n);
    vec3 b = cross(n, right);
    float side = sign(dot(cross(right, down), n));
    vec3 along = side * (a * uvRight.x + b * uvDown.x);
    vec3 across = side * (a * uvRight.y + b * uvDown.y);
    float size = max(dot(along, along), dot(across, across));
    return size > 0.0 ? normalize((along * bump.x - across * bump.y) * inversesqrt(size) + n * bump.z) : n;
}

float widened(float rough, vec3 seen) {
    float kept = length(seen * 2.0 - 1.0) + 0.01;
    if (seen.z <= 0.5 || kept >= 1.0) {
        return rough;
    }
    float spread = 2.0 * (1.0 - kept * kept) / (kept * (3.0 - kept * kept));
    return sqrt(sqrt(min(rough * rough * rough * rough + spread, 1.0)));
}

float smoothed(float rough, vec3 n) {
    vec3 right = dFdx(n);
    vec3 down = dFdy(n);
    float spread = min(0.5 * (dot(right, right) + dot(down, down)), 0.18);
    return sqrt(sqrt(clamp(rough * rough * rough * rough + spread, 0.0, 1.0)));
}

float grazing(float facing) {
    float away = clamp(1.0 - facing, 0.0, 1.0);
    return away * away * away * away * away;
}

vec3 shineFrom(Shiny s, vec3 toLamp) {
    float lamp = dot(s.n, toLamp);
    if (lamp <= 0.0) {
        return vec3(0.0);
    }
    float seen = max(dot(s.n, s.toEye), 0.001);
    vec3 between = normalize(toLamp + s.toEye);
    float middle = max(dot(s.n, between), 0.0);
    float spread = s.rough * s.rough * s.rough * s.rough;
    float peak = middle * middle * (spread - 1.0) + 1.0;
    float shape = spread / (PI * peak * peak);
    float hidden = 0.5 / (lamp * sqrt(seen * seen * (1.0 - spread) + spread) +
                          seen * sqrt(lamp * lamp * (1.0 - spread) + spread));
    vec3 bounced = s.straight + (1.0 - s.straight) * grazing(dot(s.toEye, between));
    return bounced * (shape * hidden * lamp);
}

vec3 surroundings(vec3 direction, float rough) {
    vec3 soft = mix(below.rgb, above.rgb, direction.y * 0.5 + 0.5);
    vec3 sharp = mix(below.rgb, skyLight(direction), smoothstep(-0.12, 0.02, direction.y));
    return mix(sharp, soft, rough);
}

vec3 shineShare(Shiny s) {
    vec4 r = s.rough * vec4(-1.0, -0.0275, -0.572, 0.022) + vec4(1.0, 0.0425, 1.04, -0.04);
    float seen = max(dot(s.n, s.toEye), 0.0);
    float share = min(r.x * r.x, exp2(-9.28 * seen)) * r.x + r.y;
    vec2 scale = vec2(-1.04, 1.04) * share + r.zw;
    return s.straight * scale.x + scale.y;
}

vec3 shineAround(Shiny s) { return surroundings(reflect(-s.toEye, s.n), s.rough) * shineShare(s); }
