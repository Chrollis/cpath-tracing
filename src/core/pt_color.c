#include "pt_color.h"
#include <assert.h>
#include <math.h>
#include "pt_maths.h"

Color color_clamp(Color c) {
    return (Color){clamp(c.r, 0.0, 1.0), clamp(c.g, 0.0, 1.0), clamp(c.b, 0.0, 1.0)};
}

Color color_add(Color a, Color b) {
    return (Color){a.r + b.r, a.g + b.g, a.b + b.b};
}

Color color_mul(Color a, Color b) {
    return (Color){a.r * b.r, a.g * b.g, a.b * b.b};
}

Color color_scale(Color c, double scalar) {
    return (Color){c.r * scalar, c.g * scalar, c.b * scalar};
}

Color color_lerp(Color a, Color b, double t) {
    assert(t >= 0.0 && t <= 1.0);
    double cr = a.r + (b.r - a.r) * t;
    double cg = a.g + (b.g - a.g) * t;
    double cb = a.b + (b.b - a.b) * t;
    return (Color){cr, cg, cb};
}

Color color_gamma(Color c, double gamma) {
    double inv = 1.0 / gamma;
    return (Color){pow(c.r, inv), pow(c.g, inv), pow(c.b, inv)};
}

double color_luminance(Color c) {
    return c.r * 0.2126 + c.g * 0.7152 + c.b * 0.0722;
}

Color color_tonemap(Color c) {
    double lm = color_luminance(c);
    double mapped_lm = lm / (1.0 + lm);
    double scale = mapped_lm / (lm + 1e-6);
    return color_scale(c, scale);
}

ColorSample color_sample_clamp(ColorSample c) {
    return (ColorSample){color_clamp(c.rgb), clamp(c.alpha, 0.0, 1.0)};
}

ColorSample color_sample_blend(ColorSample a, ColorSample b) {
    double ab = b.alpha * (1.0 - a.alpha);
    double cr = a.rgb.r * a.alpha + b.rgb.r * ab;
    double cg = a.rgb.g * a.alpha + b.rgb.g * ab;
    double cb = a.rgb.b * a.alpha + b.rgb.b * ab;
    double ca = a.alpha + ab;
    return (ColorSample){(Color){cr, cg, cb}, ca};
}

double srgb_channel_to_linear(double c) {
    c = clamp(c, 0.0, 1.0);
    if (c <= 0.04045) {
        return c / 12.92;
    }
    return pow((c + 0.055) / 1.055, 2.4);
}

double linear_channel_to_srgb(double value) {
    value = clamp(value, 0.0, 1.0);
    if (value <= 0.0031308) {
        return value * 12.92;
    }
    return 1.055 * pow(value, 1.0 / 2.4) - 0.055;
}

Color color_srgb_to_linear(Color c) {
    return (Color){
        srgb_channel_to_linear(c.r),
        srgb_channel_to_linear(c.g),
        srgb_channel_to_linear(c.b),
    };
}

Color color_linear_to_srgb(Color c) {
    return (Color){
        linear_channel_to_srgb(c.r),
        linear_channel_to_srgb(c.g),
        linear_channel_to_srgb(c.b),
    };
}
