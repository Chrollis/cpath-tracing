#ifndef PT_COLOR_H
#define PT_COLOR_H

typedef struct {
    double r, g, b;
} Color;

Color color_clamp(Color c);
Color color_add(Color a, Color b);
Color color_mul(Color a, Color b);
Color color_scale(Color c, double scalar);
Color color_lerp(Color a, Color b, double t);
Color color_gamma(Color c, double gamma);
double color_luminance(Color c);
Color color_tonemap(Color c);

typedef struct {
    Color rgb;
    double alpha;
} ColorSample;

ColorSample color_sample_clamp(ColorSample c);
ColorSample color_sample_blend(ColorSample a, ColorSample b);

typedef enum {
    COLOR_SPACE_LINEAR,
    COLOR_SPACE_SRGB,
} ColorSpace;

double srgb_channel_to_linear(double c);
double linear_channel_to_srgb(double value);
Color color_srgb_to_linear(Color c);
Color color_linear_to_srgb(Color c);

#endif  // PT_COLOR_H