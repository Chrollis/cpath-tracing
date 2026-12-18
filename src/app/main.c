#include <omp.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include "demo.h"
#include "pt_random.h"
#include "render.h"

int main(int argc, char** argv) {
    (void)argc, (void)argv;
    const int screen_width = 1600;
    const int screen_height = 900;
    int omp_thread_cnt = omp_get_max_threads();

    omp_set_num_threads(omp_thread_cnt);
    InitWindow(screen_width, screen_height, "CPath-Tracing");
    demo_create_programmatic_assets_and_scene_randomly(rand());

    RenderContext context = {4, 8, true};
    RenderBuffer buffer = render_buffer_create(screen_width, screen_height);
    Image img = GenImageColor(screen_width, screen_height, (Color){0, 255, 0, 255});
    Texture2D tex = LoadTextureFromImage(img);

    while (!WindowShouldClose()) {
        bool sample = IsKeyPressed(KEY_SPACE);
        if (sample) {
            uint64_t elapsed = pt_get_steady_time_ns();
            render_buffer_path_trace_once(&buffer, &DEMO_CAMERA, &DEMO_SCENE, &DEMO_ASSETS, NULL, context);
            render_buffer_convert_to_image(&buffer, &img);
            UpdateTexture(tex, img.data);
            elapsed = pt_get_steady_time_ns() - elapsed;
            printf("INFO: MAIN: %.3lf ms, %d ssp\n", elapsed * 1e-6, buffer.sample_cnt);
        }

        BeginDrawing();
        {
            ClearBackground(BLACK);
            DrawTexture(tex, 0, 0, WHITE);
        }
        EndDrawing();
    }

    UnloadTexture(tex);
    UnloadImage(img);
    render_buffer_destroy(&buffer);
    demo_destroy_assets_and_scene();
    CloseWindow();
    return 0;
}
