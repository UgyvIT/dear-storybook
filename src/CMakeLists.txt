# DearStorybook libraries. Every module lives in its own subdirectory and mirrors its public
# headers under include/dsb/<module>/.

set(DSB_GENERATED_INCLUDE_DIR "${PROJECT_BINARY_DIR}/generated/include")
configure_file(
    "${PROJECT_SOURCE_DIR}/include/dsb/version.h.in"
    "${DSB_GENERATED_INCLUDE_DIR}/dsb/version.h"
    @ONLY)

# Project-wide compile requirements and generated headers. Every DearStorybook library links it.
add_library(dsb_config INTERFACE)
add_library(DearStorybook::config ALIAS dsb_config)
set_target_properties(dsb_config PROPERTIES EXPORT_NAME config)
target_compile_features(dsb_config INTERFACE cxx_std_20)
target_include_directories(dsb_config INTERFACE
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
# The generated headers, installed with the other public headers.
target_sources(dsb_config INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${DSB_GENERATED_INCLUDE_DIR}"
    FILES "${DSB_GENERATED_INCLUDE_DIR}/dsb/version.h")

include(DsbLibrary)
include(DsbJson)
include(DsbMagicEnum)
include(DsbStb)
include(DsbCLI11)
include(DsbImGui)
include(DsbMd4c)
if(DSB_BUILD_GUI)
    include(DsbImGuiBackends)
endif()

add_subdirectory(base)
add_subdirectory(assets)
add_subdirectory(describe)
add_subdirectory(core)
add_subdirectory(image)
add_subdirectory(render)
add_subdirectory(harness)
add_subdirectory(controls)
add_subdirectory(snapshot)
add_subdirectory(services)
add_subdirectory(mcp)
add_subdirectory(mcp_tools)
add_subdirectory(app_ui)
# Before the CLI, whose `gui` command opens the window when the shell exists.
if(DSB_BUILD_GUI)
    add_subdirectory(app_platform)
endif()
add_subdirectory(cli)
add_subdirectory(main)
