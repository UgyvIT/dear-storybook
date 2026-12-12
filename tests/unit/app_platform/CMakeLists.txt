# Tests of the shell. The pacing logic is plain unit-tested; the shell itself runs for
# real (SDL3, OpenGL, Dear ImGui's backends) on SDL's offscreen video driver, which never opens
# a window on the desktop, and skips where no offscreen OpenGL context is available.
dsb_add_test(dsb_app_platform_tests
    SOURCES
        frame_pacer_test.cpp
        text_locale_test.cpp
    LIBRARIES
        dsb_app_platform_internals)

dsb_add_test(dsb_app_platform_ui_tests
    SOURCES
        gl_readback.cpp
        gl_readback.h
        main_loop_test.cpp
        run_platform_app_test.cpp
        shell_fixture.h
        streaming_texture_client.cpp
        streaming_texture_client.h
        touch_input_test.cpp
    LIBRARIES
        dsb_app_platform
        dsb_app_platform_internals
        dsb_imgui
        SDL3::SDL3
    LABELS ui)
