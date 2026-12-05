dsb_add_test(dsb_test_support_tests
    SOURCES
        golden_image_test.cpp
        golden_test.cpp
        image_matchers_test.cpp
    LIBRARIES
        dsb_image
        dsb_test_render_support)
