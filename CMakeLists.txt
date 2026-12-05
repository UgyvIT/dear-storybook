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
include(FeatureSummary)
include(GNUInstallDirs)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()

add_subdirectory(src)

if(PROJECT_IS_TOP_LEVEL)
    feature_summary(WHAT ENABLED_FEATURES DISABLED_FEATURES)
endif()
