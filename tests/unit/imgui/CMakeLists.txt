dsb_add_test(dsb_imgui_tests
    SOURCES
        det_math_test.cpp
        imgui_assert_test.cpp
        imgui_smoke_test.cpp
    LIBRARIES
        dsb_imgui
        dsb_imgui_config)
