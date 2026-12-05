# All user-facing DearStorybook build options in one place.
#
# Options default to the "developer of DearStorybook" profile when this is the top-level project
# and to the "consumer" profile (no tests, no demo, no install rules) when it is embedded through
# add_subdirectory() or FetchContent.
include_guard(GLOBAL)

include(FeatureSummary)

option(DSB_BUILD_TESTS "Build the DearStorybook test suite" ${PROJECT_IS_TOP_LEVEL})
option(DSB_BUILD_DEMO "Build the demo component library and its storybook" ${PROJECT_IS_TOP_LEVEL})
option(DSB_BUILD_GUI "Build the graphical workbench (requires SDL3 and OpenGL)" ON)
option(DSB_INSTALL "Generate install rules and the CMake package configuration" ${PROJECT_IS_TOP_LEVEL})
option(DSB_WARNINGS_AS_ERRORS "Treat compiler warnings in DearStorybook targets as errors" OFF)
option(DSB_ENABLE_SANITIZERS "Instrument the build with AddressSanitizer and UBSan" OFF)
option(DSB_ENABLE_COVERAGE "Instrument DearStorybook targets for gcov-based coverage" OFF)
option(DSB_DETERMINISTIC_IMGUI "Build Dear ImGui with the deterministic math configuration" ON)
option(DSB_USE_SYSTEM_DEPS "Prefer installed packages over fetched sources where possible" OFF)

set(DSB_IMGUI_TARGET "" CACHE STRING
    "Existing Dear ImGui target (1.92 or newer, docking branch) to use instead of the bundled one")

add_feature_info(Tests DSB_BUILD_TESTS "unit, integration, snapshot, CLI and MCP tests")
add_feature_info(Demo DSB_BUILD_DEMO "demo component library and storybook")
add_feature_info(GUI DSB_BUILD_GUI "SDL3 + OpenGL graphical workbench")
add_feature_info(Install DSB_INSTALL "install rules and find_package(DearStorybook) support")
add_feature_info(WarningsAsErrors DSB_WARNINGS_AS_ERRORS "compiler warnings fail the build")
add_feature_info(Sanitizers DSB_ENABLE_SANITIZERS "AddressSanitizer and UndefinedBehaviorSanitizer")
add_feature_info(Coverage DSB_ENABLE_COVERAGE "gcov instrumentation and the coverage report target")
add_feature_info(DeterministicImGui DSB_DETERMINISTIC_IMGUI "portable math inside Dear ImGui")
add_feature_info(SystemDeps DSB_USE_SYSTEM_DEPS "find_package() before fetching dependencies")
