# CPath-Tracing

A compact C11 path tracer with a Raylib raster preview, built as a learning
project and a study of CPU rendering, GPU shader pipelines, and C project
structure.

## Gallery

| Path tracing | Rasterization |
| --- | --- |
| <img src="assets/path-tracing.png" width="300"/> | <img src="assets/rasterization.png" width="300"> |

| Normal view | Depth view |
| --- | --- |
|  <img src="assets/normal.png" width="300"/> |  <img src="assets/depth.png" width="300"/> |

## Highlights

- Analytic sphere, triangle, and infinite-plane intersections
- BVH and uniform spatial subdivision (USS) scene acceleration
- PBR materials, GGX reflection, Fresnel, transmission, and absorption
- Monte Carlo path tracing with explicit medium stack
- Raylib raster preview with texture maps, tone mapping, procedural sky,
  normal mapping, and PCF soft shadows
- Focused unit tests for core data structures and rendering math

## Build

Requirements:

- CMake 4.0 or newer
- A C11 compiler with OpenMP support
- `glslc` from the Vulkan SDK, available in `PATH` or through `VULKAN_SDK`
- Git submodules, especially Raylib

```sh
git clone --recursive https://github.com/Chrollis/cpath-tracing.git
cd cpath-tracing

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

## Run

Usage:

```text
cpath_tracing [-w=<width>] [-s=<seed>]
```

- `-w=<width>` sets the window width. The height follows the camera aspect
  ratio. The default width is 800.
- `-s=<seed>` sets the scene generation seed.
- Options may appear in either order. Each option may appear at most once.

Linux/macOS:

```sh
./build/src/app/cpath_tracing
```

On Windows:

```powershell
.\build\src\app\cpath_tracing.exe
```

Example:

```powershell
.\build\src\app\cpath_tracing.exe -w=1280 -s=42
```

## Controls

| Input | Action |
| --- | --- |
| `Left Ctrl` | Switch between path tracing and raster preview |
| `Tab` | Cycle raster view: normal, depth, Blinn-Phong |
| `P` | Toggle perspective and orthographic projection |
| `W` / `S` | Move forward / backward |
| `A` / `D` | Strafe left / right |
| `Space` / `Left Shift` | Move up / down |
| `Left` / `Right` | Yaw |
| `Up` / `Down` | Pitch |
| `Q` / `E` | Roll |
| `Caps Lock` | Lock or unlock camera movement and rotation |
| `R` | Accumulate another path-traced sample |

## Learning Map

The project is organized around small, explicit C modules. Good entry points:

| Topic | Where to read |
| --- | --- |
| Math, vectors, matrices, color, and RNG | [`pt_maths.h`](src/core/include/pt_maths.h), [`pt_geometry.h`](src/core/include/pt_geometry.h), [`pt_color.c`](src/core/pt_color.c), [`pt_random.c`](src/core/pt_random.c) |
| Dynamic list | [`pt_list.h`](src/core/include/pt_list.h), [`pt_list.c`](src/core/pt_list.c) |
| Shapes and triangulation | [`pt_shapes.h`](src/core/include/pt_shapes.h), [`pt_shapes.c`](src/core/pt_shapes.c) |
| Scene and acceleration | [`pt_scene.c`](src/core/pt_scene.c), [`pt_bvh.c`](src/core/pt_bvh.c), [`pt_uss.c`](src/core/pt_uss.c) |
| Textures, assets, PBR, and media | [`pt_texture.c`](src/core/pt_texture.c), [`pt_assets.c`](src/core/pt_assets.c), [`pt_pbr.c`](src/core/pt_pbr.c), [`pt_medium.c`](src/core/pt_medium.c) |
| Path tracing and camera | [`pt_path.c`](src/core/pt_path.c), [`pt_camera.c`](src/core/pt_camera.c), [`path_trace.c`](src/app/path_trace.c) |
| Raster pipeline | [`raster.c`](src/app/raster.c), [`pt_raster.c`](src/core/pt_raster.c), [`mesh.frag`](src/app/shaders/mesh.frag) |
| Sky and soft shadows | [`sky.frag`](src/app/shaders/sky.frag), [`shadow.vert`](src/app/shaders/shadow.vert), [`mesh.frag`](src/app/shaders/mesh.frag) |
| Tests | [`tests/`](tests/) |

A practical reading order:

```text
maths / list
-> shapes / scene / BVH / USS
-> texture / assets / PBR / media
-> path tracing / camera
-> raster preview / shaders
```

## Scope

- The path tracer prioritizes readability and correctness over maximum speed.
- The raster pipeline is a fast preview, not a replacement for the path tracer.
- Point lights do not cast raster shadows. Every parallel light gets a tile in
  the shared shadow atlas and uses PCF filtering.
- Transparent/refractive materials are currently approximated by the path
  tracer and are not equivalently reproduced by the raster preview.

## License

This project is released under the [MIT License](LICENSE).
Raylib and other third-party components retain their own licenses in
[`third_party/`](third_party/).
