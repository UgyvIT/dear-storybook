# dsb_harness: drives stories headlessly in private ImGui contexts and captures what they draw,
# log and report. Every front end (snapshot tests, CLI, MCP, GUI canvas) renders through it.
dsb_add_library(dsb_harness DETERMINISTIC
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/action_log.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/contact_sheet.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/default_fonts.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/default_host_adapter.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/frame_input.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/log_capture.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/metrics.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/render_story.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/session_config.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/harness/story_session.h"
    SOURCES
        action_log.cpp
        bounded_append.h
        background.cpp
        background.h
        canvas_layout.cpp
        canvas_layout.h
        capture_key.cpp
        capture_key.h
        capture_region.cpp
        capture_region.h
        contact_sheet.cpp
        contact_sheet_layout.cpp
        contact_sheet_layout.h
        ctx_sink.cpp
        ctx_sink.h
        default_fonts.cpp
        default_host_adapter.cpp
        default_palette.cpp
        default_palette.h
        default_theme.cpp
        default_theme.h
        forced_states.cpp
        forced_states.h
        frame_driver.cpp
        frame_driver.h
        imgui_assert_trap.cpp
        imgui_assert_trap.h
        imgui_context_scope.cpp
        imgui_context_scope.h
        log_capture.cpp
        primitive_log.cpp
        primitive_log.h
        render_story.cpp
        session_capture.cpp
        session_capture.h
        story_context.cpp
        story_context.h
        story_metrics.cpp
        story_metrics.h
        story_session.cpp
        story_window.cpp
        story_window.h
    PUBLIC
        dsb_core
        dsb_image
        dsb_imgui
        dsb_render
    PRIVATE
        dsb_assets
        dsb_imgui_config)

# White-box access to the harness internals for their unit tests; no library links this.
add_library(dsb_harness_internals INTERFACE)
target_include_directories(dsb_harness_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_harness_internals INTERFACE dsb_harness)
