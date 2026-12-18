set(APP_SOURCES
    demo.c
    main.c
    render.c
)

add_executable(cpath_tracing ${APP_SOURCES})
target_link_libraries(cpath_tracing PRIVATE cpath_core raylib)

cpath_enable_warnings(cpath_tracing)
