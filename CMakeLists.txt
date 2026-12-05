cmake_minimum_required(VERSION 3.25...3.31)

project(DearStorybook
    VERSION 0.1.0
    DESCRIPTION "A component workbench for Dear ImGui"
    LANGUAGES C CXX)

if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
    message(FATAL_ERROR
        "In-source builds are not supported. Configure with a preset, e.g. `cmake --preset dev`.")
endif()

list(APPEND CMAKE_MODULE_PATH
    "${PROJECT_SOURCE_DIR}/cmake"
    "${PROJECT_SOURCE_DIR}/cmake/deps")

include(DsbOptions)
include(DsbSanitizers)
include(DsbDeterminism)
include(DsbTargetDefaults)
include(DsbEmbed)
include(DsbStorybook)
include(DsbInstall)
include(FeatureSummary)
include(GNUInstallDirs)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()

# Sanitizers must be enabled before the first dependency so that it is instrumented as well.
dsb_enable_sanitizers()

add_subdirectory(src)

if(DSB_BUILD_TESTS)
    enable_testing()
endif()

# After enable_testing(), because the demo registers tests of its own, and before tests/, which
# tests the demo too.
if(DSB_BUILD_DEMO)
    add_subdirectory(examples/demo)
endif()

if(DSB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(DSB_INSTALL)
    dsb_install()
endif()

dsb_add_coverage_report_target()

if(PROJECT_IS_TOP_LEVEL)
    dsb_add_lint_targets()
endif()

if(PROJECT_IS_TOP_LEVEL)
    feature_summary(WHAT ENABLED_FEATURES DISABLED_FEATURES)
endif()
