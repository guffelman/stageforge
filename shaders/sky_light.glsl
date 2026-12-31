layout(std430, set = 2, binding = 3) readonly buffer Dome { vec4 dome[]; };

const int DOME_WIDE = 48;
const int DOME_HIGH = 32;

vec2 flatOf(vec3 direction) {
    float size = length(direction.xz);
    return size > 0.0001 ? direction.xz / size : vec2(1.0, 0.0);
}

vec3 domeLight(vec3 direction) {
    float along = dot(flatOf(direction), flatOf(toSun.xyz));
    float climb = asin(clamp(direction.y, 0.0, 1.0));
    vec2 at = vec2(sqrt(clamp(0.5 - 0.5 * along, 0.0, 1.0)), sqrt(climb * 2.0 / PI));
    at *= vec2(DOME_WIDE - 1, DOME_HIGH - 1);
    ivec2 low = min(ivec2(at), ivec2(DOME_WIDE - 2, DOME_HIGH - 2));
    vec2 part = at - vec2(low);
    int first = low.y * DOME_WIDE + low.x;
    return mix(mix(dome[first].rgb, dome[first + 1].rgb, part.x),
               mix(dome[first + DOME_WIDE].rgb, dome[first + DOME_WIDE + 1].rgb, part.x), part.y);
}

vec3 skyLight(vec3 direction) {
    if (above.w > 0.0) {
        return domeLight(direction);
    }
    float rise = clamp(direction.y, 0.0, 1.0);
    vec3 sky = mix(horizon.rgb, zenith.rgb, 1.0 - pow(1.0 - rise, 4.0));
    float near = max(dot(direction, toLight.xyz), 0.0);
    return sky + light.rgb * (0.012 * pow(near, 12.0) + 0.05 * pow(near, 180.0));
}
