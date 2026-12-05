dsb_add_test(dsb_harness_tests
    SOURCES
        imgui_assert_trap_test.cpp
        imgui_context_scope_test.cpp
        log_capture_test.cpp
    LIBRARIES
        dsb_harness_internals)
