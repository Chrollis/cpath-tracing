find_program(GLSLC_EXECUTABLE NAMES glslc
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin"
)

if(NOT GLSLC_EXECUTABLE)
    message(FATAL_ERROR
        "glslc was not found. Install the Vulkan SDK or add glslc to PATH."
    )
endif()

set(APP_SOURCES
    demo.c
    main.c
    path_trace.c
    raster.c
)

set(SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
set(GENERATED_SHADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/shaders")

set(RASTER_SHADER_DEPS
    "${SHADER_SOURCE_DIR}/mesh.vert"
    "${SHADER_SOURCE_DIR}/mesh.frag"
)

set(VERTEX_SHADER "${SHADER_SOURCE_DIR}/mesh.vert")
set(FRAGMENT_SHADER "${SHADER_SOURCE_DIR}/mesh.frag")
set(VERTEX_PREPROCESSED "${GENERATED_SHADER_DIR}/vertex.preprocessed.vert")
set(FRAGMENT_PREPROCESSED "${GENERATED_SHADER_DIR}/fragment.preprocessed.frag")
set(VERTEX_SHADER_HEADER "${GENERATED_SHADER_DIR}/vertex_shader.h")
set(FRAGMENT_SHADER_HEADER "${GENERATED_SHADER_DIR}/fragment_shader.h")

add_custom_command(
    OUTPUT
        "${VERTEX_PREPROCESSED}"
        "${FRAGMENT_PREPROCESSED}"
        "${VERTEX_SHADER_HEADER}"
        "${FRAGMENT_SHADER_HEADER}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${GENERATED_SHADER_DIR}"
    COMMAND "${GLSLC_EXECUTABLE}" -E -I "${SHADER_SOURCE_DIR}"
        "${VERTEX_SHADER}" -o "${VERTEX_PREPROCESSED}"
    COMMAND "${GLSLC_EXECUTABLE}" -E -I "${SHADER_SOURCE_DIR}"
        "${FRAGMENT_SHADER}" -o "${FRAGMENT_PREPROCESSED}"
    COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${VERTEX_PREPROCESSED}"
        "-DOUTPUT=${VERTEX_SHADER_HEADER}"
        "-DVARIABLE=vertex_shader"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
    COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${FRAGMENT_PREPROCESSED}"
        "-DOUTPUT=${FRAGMENT_SHADER_HEADER}"
        "-DVARIABLE=fragment_shader"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
    DEPENDS
        ${RASTER_SHADER_DEPS}
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
    COMMENT "Preprocessing and embedding raster shaders"
    VERBATIM
)

add_executable(cpath_tracing
    ${APP_SOURCES}
    "${VERTEX_SHADER_HEADER}"
    "${FRAGMENT_SHADER_HEADER}"
)
target_include_directories(cpath_tracing PRIVATE "${GENERATED_SHADER_DIR}")
target_link_libraries(cpath_tracing PRIVATE cpath_core raylib)

cpath_enable_warnings(cpath_tracing)
