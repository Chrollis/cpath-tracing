#include "pt_color.h"
#include "pt_assert.h"
#include <math.h>
#include <string.h>
#include "pt_maths.h"

const PT_Color PT_COLOR_WHITE = {1.0, 1.0, 1.0};
const PT_Color PT_COLOR_BLACK = {0.0, 0.0, 0.0};

PT_Color pt_color_clamp(PT_Color c) {
    return (PT_Color){pt_clamp(c.r, 0.0, 1.0), pt_clamp(c.g, 0.0, 1.0), pt_clamp(c.b, 0.0, 1.0)};
}

PT_Color pt_color_add(PT_Color a, PT_Color b) {
    return (PT_Color){a.r + b.r, a.g + b.g, a.b + b.b};
}

PT_Color pt_color_cw_mul(PT_Color a, PT_Color b) {
    return (PT_Color){a.r * b.r, a.g * b.g, a.b * b.b};
}

PT_Color pt_color_mul(PT_Color c, double scalar) {
    return (PT_Color){c.r * scalar, c.g * scalar, c.b * scalar};
}

bool pt_color_eq(PT_Color a, PT_Color b) {
    return fabs(a.r - b.r) <= PT_EPS && fabs(a.g - b.g) <= PT_EPS && fabs(a.b - b.b) <= PT_EPS;
}

PT_Color pt_color_lerp(PT_Color a, PT_Color b, double t) {
    PT_ASSERT(t >= 0.0 && t <= 1.0);
    double cr = a.r + (b.r - a.r) * t;
    double cg = a.g + (b.g - a.g) * t;
    double cb = a.b + (b.b - a.b) * t;
    return (PT_Color){cr, cg, cb};
}

PT_Color pt_color_gamma(PT_Color c, double gamma) {
    double inv = 1.0 / gamma;
    return (PT_Color){pow(c.r, inv), pow(c.g, inv), pow(c.b, inv)};
}

double pt_color_luminance(PT_Color c) {
    return c.r * 0.2126 + c.g * 0.7152 + c.b * 0.0722;
}

PT_Color pt_color_tonemap(PT_Color c) {
    double lm = pt_color_luminance(c);
    double mapped_lm = lm / (1.0 + lm);
    double scale = mapped_lm / (lm + 1e-6);
    return pt_color_mul(c, scale);
}

PT_ColorSample pt_color_sample_clamp(PT_ColorSample c) {
    return (PT_ColorSample){pt_color_clamp(c.rgb), pt_clamp(c.alpha, 0.0, 1.0)};
}

PT_ColorSample pt_color_sample_blend(PT_ColorSample a, PT_ColorSample b) {
    double ab = b.alpha * (1.0 - a.alpha);
    double cr = a.rgb.r * a.alpha + b.rgb.r * ab;
    double cg = a.rgb.g * a.alpha + b.rgb.g * ab;
    double cb = a.rgb.b * a.alpha + b.rgb.b * ab;
    double ca = a.alpha + ab;
    return (PT_ColorSample){(PT_Color){cr, cg, cb}, ca};
}

double pt_srgb_channel_to_linear(double c) {
    c = pt_clamp(c, 0.0, 1.0);
    if (c <= 0.04045) {
        return c / 12.92;
    }
    return pow((c + 0.055) / 1.055, 2.4);
}

double pt_linear_channel_to_srgb(double value) {
    value = pt_clamp(value, 0.0, 1.0);
    if (value <= 0.0031308) {
        return value * 12.92;
    }
    return 1.055 * pow(value, 1.0 / 2.4) - 0.055;
}

PT_Color pt_color_srgb_to_linear(PT_Color c) {
    return (PT_Color){
        pt_srgb_channel_to_linear(c.r),
        pt_srgb_channel_to_linear(c.g),
        pt_srgb_channel_to_linear(c.b),
    };
}

PT_Color pt_color_linear_to_srgb(PT_Color c) {
    return (PT_Color){
        pt_linear_channel_to_srgb(c.r),
        pt_linear_channel_to_srgb(c.g),
        pt_linear_channel_to_srgb(c.b),
    };
}

static inline uint8_t pt_color_double_to_uint8(double x) {
    if (x <= 0.0) return 0;
    if (x >= 1.0) return 255;
    return (uint8_t)floor(x * 255.0 + 0.5);
}

uint32_t pt_color_to_R8G8B8A8(PT_Color c) {
    uint8_t bytes[4] = {
        pt_color_double_to_uint8(c.r),
        pt_color_double_to_uint8(c.g),
        pt_color_double_to_uint8(c.b),
        255u,
    };
    uint32_t packed = 0;
    memcpy(&packed, bytes, sizeof(bytes));
    return packed;
}

uint32_t pt_color_sample_to_R8G8B8A8(PT_ColorSample c) {
    uint8_t bytes[4] = {
        pt_color_double_to_uint8(c.rgb.r),
        pt_color_double_to_uint8(c.rgb.g),
        pt_color_double_to_uint8(c.rgb.b),
        pt_color_double_to_uint8(c.alpha),
    };
    uint32_t packed = 0;
    memcpy(&packed, bytes, sizeof(bytes));
    return packed;
}
