const float MOST_SQUEEZED = 0.9995;

vec3 toneCurve(vec3 x) {
    x = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    x = clamp(x, 0.0, 1.0);
    return mix(12.92 * x, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, x));
}

vec3 beforeToneCurve(vec3 shown) {
    vec3 y = mix(shown / 12.92, pow((shown + 0.055) / 1.055, vec3(2.4)), step(0.04045, shown));
    vec3 a = 2.51 - 2.43 * y;
    vec3 b = 0.03 - 0.59 * y;
    return (sqrt(b * b + 0.56 * a * y) - b) / (2.0 * a);
}

float brightest(vec3 color) { return max(color.r, max(color.g, color.b)); }

vec3 squeezed(vec3 color) {
    float most = brightest(color);
    return color * min(1.0 / (1.0 + most), MOST_SQUEEZED / max(most, 1e-6));
}

vec3 unsqueezed(vec3 color) { return color / max(1.0 - brightest(color), 1.0 - MOST_SQUEEZED); }
