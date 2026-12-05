# dsb_harness: drives stories headlessly in private ImGui contexts and captures what they draw,
# log and report. Every front end (snapshot tests, CLI, MCP, GUI canvas) renders through it.
dsb_add_library(dsb_harness DETERMINISTIC
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/default_host_adapter.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/log_capture.h"
    SOURCES
        default_fonts.cpp
        default_fonts.h
        default_host_adapter.cpp
        default_palette.cpp
        default_palette.h
        default_theme.cpp
        default_theme.h
        imgui_assert_trap.cpp
        imgui_assert_trap.h
        imgui_context_scope.cpp
        imgui_context_scope.h
        log_capture.cpp
    PUBLIC
        dsb_core
        dsb_imgui
    PRIVATE
        dsb_assets
        dsb_imgui_config)

# White-box access to the harness internals for their unit tests; no library links this.
add_library(dsb_harness_internals INTERFACE)
target_include_directories(dsb_harness_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_harness_internals INTERFACE dsb_harness)
