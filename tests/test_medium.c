#include "pt_medium.h"
#include <math.h>
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static bool near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static bool color_near(PT_Color a, PT_Color b) {
    return near(a.r, b.r) && near(a.g, b.g) && near(a.b, b.b);
}

static bool color_finite(PT_Color c) {
    return isfinite(c.r) && isfinite(c.g) && isfinite(c.b);
}

int main(void) {
    PT_Color white_absorption =
        pt_medium_absorption_from_base_color((PT_Color){1.0, 1.0, 1.0});
    CHECK(color_near(white_absorption, PT_COLOR_BLACK));

    PT_Color base = {0.5, 0.25, 0.1};
    PT_Color absorption = pt_medium_absorption_from_base_color(base);
    CHECK(near(absorption.r, -log(0.5)));
    CHECK(near(absorption.g, -log(0.25)));
    CHECK(near(absorption.b, -log(0.1)));
    CHECK(color_finite(absorption));

    PT_Color unit_transmittance = pt_medium_transmittance(absorption, 1.0);
    CHECK(color_near(unit_transmittance, base));
    CHECK(color_near(pt_medium_transmittance(absorption, 0.0), PT_COLOR_WHITE));

    PT_Color double_transmittance = pt_medium_transmittance(absorption, 2.0);
    CHECK(near(double_transmittance.r, base.r * base.r));
    CHECK(near(double_transmittance.g, base.g * base.g));
    CHECK(near(double_transmittance.b, base.b * base.b));

    PT_Color black_absorption =
        pt_medium_absorption_from_base_color((PT_COLOR_BLACK));
    CHECK(color_finite(black_absorption));
    CHECK(black_absorption.r > 0.0 && black_absorption.g > 0.0 && black_absorption.b > 0.0);

    PT_Color clamped_absorption =
        pt_medium_absorption_from_base_color((PT_Color){2.0, -1.0, 0.5});
    CHECK(near(clamped_absorption.r, 0.0));
    CHECK(near(clamped_absorption.b, -log(0.5)));
    CHECK(clamped_absorption.g > 0.0 && isfinite(clamped_absorption.g));
    return 0;
}
