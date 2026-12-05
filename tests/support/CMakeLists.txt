# Shared test infrastructure: main(), fixtures, matchers and golden-file helpers.
add_library(dsb_test_support STATIC
    test_main.cpp)
target_link_libraries(dsb_test_support PUBLIC GTest::gtest GTest::gmock dsb_config)
target_include_directories(dsb_test_support PUBLIC "${PROJECT_SOURCE_DIR}/tests")
dsb_target_defaults(dsb_test_support FOLDER tests)
