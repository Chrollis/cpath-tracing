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
    "${SHADER_SOURCE_DIR}/sky.vert"
    "${SHADER_SOURCE_DIR}/sky.frag"
    "${SHADER_SOURCE_DIR}/shadow.vert"
    "${SHADER_SOURCE_DIR}/shadow.frag"
    "${SHADER_SOURCE_DIR}/common/tonemap.glsl"
)

set(GENERATED_SHADER_HEADERS "")

function(cpath_embed_shader shader_name stage file_name variable_name)
    set(input "${SHADER_SOURCE_DIR}/${file_name}")
    set(preprocessed "${GENERATED_SHADER_DIR}/${shader_name}.preprocessed.${stage}")
    set(header "${GENERATED_SHADER_DIR}/${variable_name}.h")

    add_custom_command(
        OUTPUT "${preprocessed}" "${header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${GENERATED_SHADER_DIR}"
        COMMAND "${GLSLC_EXECUTABLE}" -E -I "${SHADER_SOURCE_DIR}"
            "${input}" -o "${preprocessed}"
        COMMAND "${CMAKE_COMMAND}"
            "-DINPUT=${preprocessed}"
            "-DOUTPUT=${header}"
            "-DVARIABLE=${variable_name}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
        DEPENDS
            "${input}"
            ${RASTER_SHADER_DEPS}
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake"
        COMMENT "Preprocessing and embedding ${file_name}"
        VERBATIM
    )

    set(GENERATED_SHADER_HEADERS
        ${GENERATED_SHADER_HEADERS}
        "${header}"
        PARENT_SCOPE
    )
endfunction()

cpath_embed_shader(vertex vert mesh.vert mesh_vert)
cpath_embed_shader(fragment frag mesh.frag mesh_frag)
cpath_embed_shader(sky_vertex vert sky.vert sky_vert)
cpath_embed_shader(sky_fragment frag sky.frag sky_frag)
cpath_embed_shader(shadow_vertex vert shadow.vert shadow_vert)
cpath_embed_shader(shadow_fragment frag shadow.frag shadow_frag)

add_executable(cpath_tracing ${APP_SOURCES} ${GENERATED_SHADER_HEADERS})
target_include_directories(cpath_tracing PRIVATE "${GENERATED_SHADER_DIR}")
target_link_libraries(cpath_tracing PRIVATE cpath_core raylib)

cpath_enable_warnings(cpath_tracing)
