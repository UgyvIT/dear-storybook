# dsb_app_platform: the native shell of the graphical workbench. An SDL3 window with an OpenGL
# 3.2 core context, the Dear ImGui context with its SDL3 and OpenGL 3 backends, and an idle
# throttled main loop that runs a PlatformClient one frame at a time. Built with DSB_BUILD_GUI.
dsb_add_library(dsb_app_platform
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/app_platform/platform_client.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/app_platform/run_platform_app.h"
    SOURCES
        frame_pacer.cpp
        frame_pacer.h
        gl_context.cpp
        gl_context.h
        gl_functions.cpp
        gl_functions.h
        imgui_backends.cpp
        imgui_backends.h
        main_loop.cpp
        main_loop.h
        run_platform_app_native.cpp
        sdl_error.cpp
        sdl_error.h
        sdl_video.cpp
        sdl_video.h
        sdl_window.cpp
        sdl_window.h
        shell.cpp
        shell.h
    PUBLIC
        dsb_base
        dsb_imgui
    PRIVATE
        dsb_imgui_backends
        SDL3::SDL3)

# White-box access to the shell's internals for their unit tests; no library links this.
add_library(dsb_app_platform_internals INTERFACE)
target_include_directories(dsb_app_platform_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_app_platform_internals INTERFACE dsb_app_platform SDL3::SDL3)
