# Shared test infrastructure: main(), fixtures, matchers and golden-file helpers.
add_library(dsb_test_support STATIC
    expected_access.h
    found.h
    golden.cpp
    golden.h
    image_matchers.h
    json_schema_check.cpp
    json_schema_check.h
    temp_dir.cpp
    temp_dir.h
    test_main.cpp)
target_link_libraries(dsb_test_support PUBLIC GTest::gtest GTest::gmock dsb_config PRIVATE dsb_base)
target_compile_definitions(dsb_test_support PRIVATE
    DSB_GOLDEN_DIR="${PROJECT_SOURCE_DIR}/tests/golden"
    DSB_GOLDEN_ACTUAL_DIR="${PROJECT_BINARY_DIR}/golden-actual")
target_include_directories(dsb_test_support PUBLIC "${PROJECT_SOURCE_DIR}/tests")
dsb_target_defaults(dsb_test_support FOLDER tests)

# Rendering test infrastructure: pixel-exact golden PNG comparison and a private ImGui context
# drawn by the software renderer. Separate so that tests without images or ImGui do not link it.
add_library(dsb_test_render_support STATIC
    golden_image.cpp
    golden_image.h
    imgui_fixture.cpp
    imgui_fixture.h
    scripted_input.cpp
    scripted_input.h
    wcag.h)
target_link_libraries(dsb_test_render_support PUBLIC dsb_test_support dsb_render dsb_imgui dsb_image)
dsb_target_defaults(dsb_test_render_support FOLDER tests)

# A registry of fixture stories for the tests of the services and the front ends.
add_library(dsb_test_storybook STATIC
    fixture_storybook.cpp
    fixture_storybook.h)
target_link_libraries(dsb_test_storybook PUBLIC dsb_test_support dsb_core PRIVATE dsb_imgui)
dsb_target_defaults(dsb_test_storybook FOLDER tests)

# An in-test MCP client for the tests of the MCP server and of the storybook's tools.
add_library(dsb_test_mcp_client STATIC
    mcp_client.cpp
    mcp_client.h)
target_link_libraries(dsb_test_mcp_client PUBLIC dsb_test_support dsb_mcp)
dsb_target_defaults(dsb_test_mcp_client FOLDER tests)
