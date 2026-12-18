#ifndef PT_COLOR_H
#define PT_COLOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct PT_Color {
    double r, g, b;
} PT_Color;

extern const PT_Color PT_COLOR_WHITE;
extern const PT_Color PT_COLOR_BLACK;

PT_Color pt_color_clamp(PT_Color c);
PT_Color pt_color_add(PT_Color a, PT_Color b);
PT_Color pt_color_cw_mul(PT_Color a, PT_Color b);
PT_Color pt_color_mul(PT_Color c, double scalar);
bool pt_color_eq(PT_Color a, PT_Color b);
PT_Color pt_color_lerp(PT_Color a, PT_Color b, double t);
PT_Color pt_color_gamma(PT_Color c, double gamma);
double pt_color_luminance(PT_Color c);
PT_Color pt_color_tonemap(PT_Color c);

typedef struct PT_ColorSample {
    PT_Color rgb;
    double alpha;
} PT_ColorSample;

PT_ColorSample pt_color_sample_clamp(PT_ColorSample c);
PT_ColorSample pt_color_sample_blend(PT_ColorSample a, PT_ColorSample b);

typedef enum PT_ColorSpace {
    PT_COLOR_SPACE_LINEAR,
    PT_COLOR_SPACE_SRGB,
} PT_ColorSpace;

double pt_srgb_channel_to_linear(double c);
double pt_linear_channel_to_srgb(double value);
PT_Color pt_color_srgb_to_linear(PT_Color c);
PT_Color pt_color_linear_to_srgb(PT_Color c);

// Native-endian packed word whose memory bytes are R, G, B, A.
uint32_t pt_color_to_R8G8B8A8(PT_Color c);
uint32_t pt_color_sample_to_R8G8B8A8(PT_ColorSample c);

#endif  // PT_COLOR_H
