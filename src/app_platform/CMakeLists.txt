# dsb_app_platform: the shell of the graphical workbench. An SDL3 window with an OpenGL 3.2 core
# context (WebGL 2 in the browser), the Dear ImGui context with its SDL3 and OpenGL 3 backends,
# and an idle throttled main loop that runs a PlatformClient one frame at a time. Built with
# DSB_BUILD_GUI.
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
        sdl_error.cpp
        sdl_error.h
        sdl_video.cpp
        sdl_video.h
        sdl_window.cpp
        sdl_window.h
        shell.cpp
        shell.h
        text_locale.cpp
        text_locale.h
        touch_fallback.cpp
        touch_fallback.h
        touch_input.cpp
        touch_input.h
    PUBLIC
        dsb_base
        dsb_imgui
    PRIVATE
        dsb_imgui_backends
        SDL3::SDL3)

# Natively the shell runs its loop itself; in the browser, the page calls it once per refresh.
if(EMSCRIPTEN)
    target_sources(dsb_app_platform PRIVATE run_platform_app_web.cpp)
else()
    target_sources(dsb_app_platform PRIVATE run_platform_app_native.cpp)
endif()

# White-box access to the shell's internals for their unit tests; no library links this.
add_library(dsb_app_platform_internals INTERFACE)
target_include_directories(dsb_app_platform_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_app_platform_internals INTERFACE dsb_app_platform SDL3::SDL3)
