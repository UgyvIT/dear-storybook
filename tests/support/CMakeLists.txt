# Shared test infrastructure: main(), fixtures, matchers and golden-file helpers.
add_library(dsb_test_support STATIC
    golden.cpp
    golden.h
    image_matchers.h
    temp_dir.cpp
    temp_dir.h
    test_main.cpp)
target_link_libraries(dsb_test_support PUBLIC GTest::gtest GTest::gmock dsb_config PRIVATE dsb_base)
target_compile_definitions(dsb_test_support PRIVATE
    DSB_GOLDEN_DIR="${PROJECT_SOURCE_DIR}/tests/golden"
    DSB_GOLDEN_ACTUAL_DIR="${PROJECT_BINARY_DIR}/golden-actual")
target_include_directories(dsb_test_support PUBLIC "${PROJECT_SOURCE_DIR}/tests")
dsb_target_defaults(dsb_test_support FOLDER tests)
