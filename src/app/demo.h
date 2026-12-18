#ifndef DEMO_H
#define DEMO_H

#include <stdint.h>
#include "pt_assets.h"
#include "pt_camera.h"
#include "pt_scene.h"

extern PT_AssetLib DEMO_ASSETS;
extern PT_Scene DEMO_SCENE;
extern PT_Camera DEMO_CAMERA;

void demo_destroy_assets_and_scene(void);
void demo_create_programmatic_assets_and_scene_randomly(uint32_t seed);

#endif  // DEMO_H
