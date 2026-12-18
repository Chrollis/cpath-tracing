#include <omp.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include "demo.h"
#include "path_trace.h"
#include "pt_random.h"
#include "raster.h"

int main(int argc, char** argv) {
    (void)argc, (void)argv;
    const int window_width = 1600;
    const int window_height = 900;
    int omp_thread_count = omp_get_max_threads();

    omp_set_num_threads(omp_thread_count);
    InitWindow(window_width, window_height, "CPath-Tracing");
    demo_create_programmatic_assets_and_scene_randomly(rand());

    PathTraceConfig path_config = {4, 8, true};
    PathTraceBuffer path_buffer = path_trace_buffer_create(window_width, window_height);
    RasterRenderer raster_renderer = raster_renderer_create(&DEMO_SCENE, &DEMO_ASSETS);
    Image present_image = GenImageColor(window_width, window_height, (Color){0, 255, 0, 255});
    Texture2D present_texture = LoadTextureFromImage(present_image);

    bool flag = false;

    while (!WindowShouldClose()) {
        bool trace_sample = IsKeyPressed(KEY_SPACE);
        if (IsKeyPressed(KEY_ENTER)) flag = !flag;

        if (trace_sample) {
            uint64_t elapsed = pt_get_steady_time_ns();
            path_trace_buffer_trace_once(&path_buffer, &DEMO_CAMERA, &DEMO_SCENE, &DEMO_ASSETS, NULL, path_config);
            path_trace_buffer_to_image(&path_buffer, &present_image);
            UpdateTexture(present_texture, present_image.data);
            elapsed = pt_get_steady_time_ns() - elapsed;
            printf("INFO: MAIN: %.3lf ms, %d ssp\n", elapsed * 1e-6, path_buffer.sample_count);
        }

        BeginDrawing();
        {
            ClearBackground(BLACK);
            if (flag) {
                raster_renderer_draw(&raster_renderer, &DEMO_CAMERA);
            } else
                DrawTexture(present_texture, 0, 0, WHITE);
        }
        EndDrawing();
    }

    UnloadTexture(present_texture);
    UnloadImage(present_image);
    raster_renderer_destroy(&raster_renderer);
    path_trace_buffer_destroy(&path_buffer);
    demo_destroy_assets_and_scene();
    CloseWindow();
    return 0;
}
