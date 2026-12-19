vec3 tonemap(vec3 color) {
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float mapped = luminance / (1.0 + luminance);
    return color * (mapped / (luminance + 1e-6));
}

vec3 linear_to_srgb(vec3 color) {
    color = clamp(color, 0.0, 1.0);
    vec3 low = color * 12.92;
    vec3 high = 1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055;
    return mix(low, high, step(vec3(0.0031308), color));
}
