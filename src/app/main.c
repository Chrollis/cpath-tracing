#include "pt_assert.h"
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <omp.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "demo.h"
#include "path_trace.h"
#include "pt_random.h"
#include "raster.h"

static void trace_and_present(
    PathTraceBuffer* buffer, Image* image, Texture2D* texture, PathTraceConfig config, const char* state) {
    uint64_t elapsed = pt_get_steady_time_ns();
    path_trace_buffer_trace_once(buffer, &DEMO_CAMERA, &DEMO_SCENE, &DEMO_ASSETS, NULL, config);
    path_trace_buffer_to_image(buffer, image);
    UpdateTexture(*texture, image->data);
    elapsed = pt_get_steady_time_ns() - elapsed;
    TraceLog(LOG_INFO, "MAIN: %.3lf ms, %d ssp; %s\n", elapsed * 1e-6, buffer->sample_count, state);
}

static bool parse_int_option(const char* argument, const char* prefix, int* value) {
    PT_ASSERT(argument != NULL && prefix != NULL && value != NULL);

    size_t prefix_len = strlen(prefix);
    if (strncmp(argument, prefix, prefix_len) != 0) return false;

    const char* number = argument + prefix_len;
    if (*number == '\0') return false;

    char* end = NULL;
    errno = 0;
    long parsed = strtol(number, &end, 10);
    if (end == number || *end != '\0' || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }

    *value = (int)parsed;
    return true;
}

static void print_usage(const char* program) {
    fprintf(stderr, "Usage: %s [-w=<width>] [-s=<seed>]\n", program);
}

int main(int argc, char** argv) {
    uint32_t seed = rand();
    int window_width = 800;

    if (argc > 3) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    bool width_set = false;
    bool seed_set = false;

    for (int i = 1; i < argc; ++i) {
        int value = 0;

        if (parse_int_option(argv[i], "-w=", &value)) {
            if (width_set || value <= 0) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            width_set = true;
            window_width = value;
        } else if (parse_int_option(argv[i], "-s=", &value)) {
            if (seed_set) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            seed_set = true;
            seed = (uint32_t)value;
        } else {
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    demo_create_programmatic_assets_and_scene_randomly(seed);
    int window_height = window_width / DEMO_CAMERA.aspect;
    int omp_thread_count = omp_get_max_threads();

    omp_set_num_threads(omp_thread_count);
    InitWindow(window_width, window_height, "CPath-Tracing");

    PathTraceConfig path_config = {4, 8, true};
    PathTraceBuffer path_buffer = path_trace_buffer_create(window_width, window_height);
    RasterRenderer raster_renderer = raster_renderer_create(&DEMO_SCENE, &DEMO_ASSETS);
    raster_renderer.view_mode = RASTER_VIEW_BLINN_PHONG;

    Image present_image = GenImageColor(window_width, window_height, (Color){0, 0, 0, 255});
    Texture2D present_texture = LoadTextureFromImage(present_image);
    trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "initialised");

    bool is_raster = false;
    bool cam_locked = false;
    PT_Vector3D move_dir = {0};
    PT_Vector3D rotate_dir = {0};

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_LEFT_CONTROL)) {
            if (is_raster) {
                is_raster = false;
                trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "path tracing");
            } else {
                is_raster = true;
                TraceLog(LOG_INFO, "MAIN: rasterizing\n");
            }
        }
        if (IsKeyPressed(KEY_TAB)) {
            raster_renderer.view_mode += 1;
            raster_renderer.view_mode %= 3;
        }
        if (IsKeyPressed(KEY_P)) {
            DEMO_CAMERA.kind =
                DEMO_CAMERA.kind == PT_PROJECTION_PERSPECTIVE ? PT_PROJECTION_ORTHOGONAL : PT_PROJECTION_PERSPECTIVE;
            path_trace_buffer_reset(&path_buffer);
            if (!is_raster) {
                trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "projection");
            }
        }
        if (IsKeyPressed(KEY_CAPS_LOCK)) {
            cam_locked = !cam_locked;
        }
        if (!cam_locked) {
            if (is_raster) {
                move_dir.x = (double)IsKeyDown(KEY_W) - IsKeyDown(KEY_S);
                move_dir.y = (double)IsKeyDown(KEY_D) - IsKeyDown(KEY_A);
                move_dir.z = (double)IsKeyDown(KEY_SPACE) - IsKeyDown(KEY_LEFT_SHIFT);
            } else {
                move_dir.x = (double)IsKeyPressed(KEY_W) - IsKeyPressed(KEY_S);
                move_dir.y = (double)IsKeyPressed(KEY_D) - IsKeyPressed(KEY_A);
                move_dir.z = (double)IsKeyPressed(KEY_SPACE) - IsKeyPressed(KEY_LEFT_SHIFT);
            }
            if (!(move_dir.x == 0.0 && move_dir.y == 0.0 && move_dir.z == 0.0)) {
                path_trace_buffer_reset(&path_buffer);
                if (DEMO_CAMERA.kind == PT_PROJECTION_ORTHOGONAL) {
                    DEMO_CAMERA.ortho_h *= pow(0.99, move_dir.x);
                    DEMO_CAMERA.ortho_h = pt_clamp(DEMO_CAMERA.ortho_h, 0.05, 1000.0);
                    move_dir.x = 0.0;
                }
                pt_camera_move_vec(&DEMO_CAMERA, pt_vector3d_mul(move_dir, is_raster ? 0.01 : 1.0));
                if (!is_raster) trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "moved");
            }

            if (is_raster) {
                rotate_dir.x = (double)IsKeyDown(KEY_LEFT) - IsKeyDown(KEY_RIGHT);
                rotate_dir.y = (double)IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN);
                rotate_dir.z = (double)IsKeyDown(KEY_E) - IsKeyDown(KEY_Q);
            } else {
                rotate_dir.x = (double)IsKeyPressed(KEY_LEFT) - IsKeyPressed(KEY_RIGHT);
                rotate_dir.y = (double)IsKeyPressed(KEY_UP) - IsKeyPressed(KEY_DOWN);
                rotate_dir.z = (double)IsKeyPressed(KEY_E) - IsKeyPressed(KEY_Q);
            }
            if (!(rotate_dir.x == 0.0 && rotate_dir.y == 0.0 && rotate_dir.z == 0.0)) {
                path_trace_buffer_reset(&path_buffer);
                pt_camera_rotate_vec(&DEMO_CAMERA, pt_vector3d_mul(rotate_dir, is_raster ? 0.03 : 3.0));
                if (!is_raster)
                    trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "rotated");
            }
        }
        if (!is_raster && IsKeyPressed(KEY_R))
            trace_and_present(&path_buffer, &present_image, &present_texture, path_config, "sampled");

        BeginDrawing();
        {
            ClearBackground(BLACK);
            if (is_raster) {
                raster_renderer_draw(&raster_renderer, &DEMO_CAMERA);
            } else {
                DrawTexture(present_texture, 0, 0, WHITE);
            }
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
