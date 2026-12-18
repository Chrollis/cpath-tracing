cmake_minimum_required(VERSION 4.0)
project(cpath_tracing VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/raylib EXCLUDE_FROM_ALL)
find_package(OpenMP REQUIRED)

file(GLOB CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c")
add_library(cpath_core STATIC ${CORE_SOURCES})
target_include_directories(cpath_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src/core/include")
target_link_libraries(cpath_core PUBLIC OpenMP::OpenMP_C)

if(NOT WIN32)
    target_link_libraries(cpath_core PUBLIC m)
endif()

file(GLOB APP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/app/*.c")
add_executable(cpath_tracing ${APP_SOURCES})
target_link_libraries(cpath_tracing PRIVATE cpath_core raylib)

if(MSVC)
    target_compile_options(cpath_core PRIVATE /W4 /utf-8)
    target_compile_options(cpath_tracing PRIVATE /W4 /utf-8)
else()
    target_compile_options(cpath_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(cpath_tracing PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_list tests/test_list.c)
    target_link_libraries(test_list PRIVATE cpath_core)
    add_test(NAME test_list COMMAND test_list)

    add_executable(test_uss tests/test_uss.c)
    target_link_libraries(test_uss PRIVATE cpath_core)
    add_test(NAME test_uss COMMAND test_uss)

    add_executable(test_scene tests/test_scene.c)
    target_link_libraries(test_scene PRIVATE cpath_core)
    add_test(NAME test_scene COMMAND test_scene)

    add_executable(test_assets tests/test_assets.c)
    target_link_libraries(test_assets PRIVATE cpath_core)
    add_test(NAME test_assets COMMAND test_assets)

    add_executable(test_pbr tests/test_pbr.c)
    target_link_libraries(test_pbr PRIVATE cpath_core)
    add_test(NAME test_pbr COMMAND test_pbr)

    add_executable(test_medium tests/test_medium.c)
    target_link_libraries(test_medium PRIVATE cpath_core)
    add_test(NAME test_medium COMMAND test_medium)

    add_executable(test_camera tests/test_camera.c)
    target_link_libraries(test_camera PRIVATE cpath_core)
    add_test(NAME test_camera COMMAND test_camera)

    add_executable(test_shapes tests/test_shapes.c)
    target_link_libraries(test_shapes PRIVATE cpath_core)
    add_test(NAME test_shapes COMMAND test_shapes)

    add_executable(test_raster tests/test_raster.c)
    target_link_libraries(test_raster PRIVATE cpath_core)
    add_test(NAME test_raster COMMAND test_raster)
endif()
