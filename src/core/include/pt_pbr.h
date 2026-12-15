#ifndef PT_PBR_H
#define PT_PBR_H

#include <stdbool.h>
#include <stdint.h>
#include "pt_color.h"
#include "pt_geometry.h"
#include "pt_medium.h"
#include "pt_random.h"
#include "pt_texture.h"

typedef struct {
    PT_Color base_color;
    double opacity, transmission;
    double metallic, roughness, thickness;

    uint32_t color_texture_index;
    uint32_t normal_texture_index;
    uint32_t absorption_transmission_texture_index;  // [rgb, a] = [absorbtion, transmission]
    uint32_t extra_texture_index;                    // [r, g, b] = [metallic, roughness, thickness]

    uint32_t medium_index;
} PT_PBRMaterial;

typedef enum {
    PT_PBR_EVENT_REFLECT,
    PT_PBR_EVENT_TRANSMIT,
} PT_PBREventKind;

typedef struct {
    PT_Ray outgoing;
    PT_Color attenuation;
    PT_PBREventKind event;
} PT_PBRScatterResult;

#endif  // PT_PBR_H