const int MIRROR_HALVINGS = 5;
const float MIRROR_THICK = 2.0;
const float MIRROR_EDGE = 0.9;
const float LOWEST_RISE = 0.005;

vec4 behindAt(vec2 at) { return textureLod(sampler2D(behindPicture, behindWrap), vec2(at.x, -at.y) * 0.5 + 0.5, 0.0); }

vec3 mirrorEnd(vec3 direction) {
    vec4 far = viewProjection * vec4(direction, 0.0);
    if (far.w > 0.0001) {
        return vec3(far.xy / far.w, 0.0);
    }
    float reach = 0.9 * dot(world - eye.xyz, forward.xyz) / max(-far.w, 0.0001);
    vec3 at = world + direction * reach;
    vec4 seen = viewProjection * vec4(at, 1.0);
    return vec3(seen.xy / seen.w, nearness(at));
}

float depthBelow(vec3 at) {
    vec4 here = viewProjection * vec4(at, 1.0);
    return max(-behindAt(here.xy / here.w).a, 0.0);
}

vec3 mirroredLight(vec3 direction, float rough) {
    direction = normalize(vec3(direction.x, max(direction.y, LOWEST_RISE), direction.z));
    vec3 open = surroundings(direction, rough);
    int steps = int(horizon.w);
    if (steps == 0) {
        return open;
    }
    vec4 here = viewProjection * vec4(world, 1.0);
    vec3 start = vec3(here.xy / here.w, nearness(world));
    vec3 way = mirrorEnd(direction) - start;
    vec2 room = (sign(way.xy) - start.xy) / mix(way.xy, vec2(1e-6), lessThan(abs(way.xy), vec2(1e-6)));
    way *= clamp(min(room.x, room.y), 0.0, 1.0);
    float turn = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))) + right.w);
    float before = 0.0;
    for (int at = 0; at < steps; ++at) {
        float share = (float(at) + turn) / float(steps);
        share *= share;
        vec3 spot = start + way * share;
        float found = behindAt(spot.xy).a;
        if (found <= spot.z) {
            before = share;
            continue;
        }
        float after = share;
        for (int halving = 0; halving < MIRROR_HALVINGS; ++halving) {
            float middle = 0.5 * (before + after);
            spot = start + way * middle;
            if (behindAt(spot.xy).a > spot.z) {
                after = middle;
            } else {
                before = middle;
            }
        }
        spot = start + way * after;
        vec4 hit = behindAt(spot.xy);
        float away = 1.0 / max(spot.z, 1e-5);
        if (away - 1.0 / max(hit.a, 1e-5) > MIRROR_THICK + 0.05 * away) {
            before = share;
            continue;
        }
        vec2 edge = smoothstep(MIRROR_EDGE, 1.0, abs(spot.xy));
        return mix(unsqueezed(hit.rgb) / eye.w, open, max(edge.x, edge.y));
    }
    return open;
}
