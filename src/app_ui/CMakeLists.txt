# dsb_app_ui: the workbench GUI without a platform: theme, widgets, panels and the story host.
# It draws into whatever ImGui context is current, so the same code runs in the SDL3 window and
# headlessly in the UI snapshot tests (software renderer, deterministic floating point).
dsb_add_library(dsb_app_ui DETERMINISTIC
    SOURCES
        app_context.h
        app_state.cpp
        app_state.h
        canvas_input.cpp
        canvas_input.h
        canvas_layout.cpp
        canvas_layout.h
        canvas_texture.cpp
        canvas_texture.h
        commands.cpp
        commands.h
        deep_link.cpp
        deep_link.h
        fuzzy_match.cpp
        fuzzy_match.h
        imgui_flags.h
        panel.cpp
        panel.h
        panels/canvas_messages.cpp
        panels/canvas_messages.h
        panels/canvas_paint.cpp
        panels/canvas_paint.h
        panels/canvas_panel.cpp
        panels/canvas_panel.h
        panels/canvas_toolbar.cpp
        panels/controls_panel.cpp
        panels/controls_panel.h
        panels/save_story_dialog.cpp
        panels/save_story_dialog.h
        panels/sidebar_tree_model.cpp
        panels/sidebar_tree_model.h
        settings.cpp
        settings.h
        settings_directory.cpp
        settings_json.cpp
        shortcuts.cpp
        shortcuts.h
        status_bar.cpp
        status_bar.h
        story_host.cpp
        story_host.h
        theme/apply_colors.cpp
        theme/apply_theme.cpp
        theme/apply_theme.h
        theme/color.h
        theme/fonts.cpp
        theme/fonts.h
        theme/palette_dark.cpp
        theme/palette_light.cpp
        theme/palettes.h
        theme/tokens.cpp
        theme/tokens.h
        widgets/badge.cpp
        widgets/badge.h
        widgets/button.cpp
        widgets/button.h
        widgets/empty_state.cpp
        widgets/empty_state.h
        widgets/icon_button.cpp
        widgets/icon_button.h
        widgets/key_hint.cpp
        widgets/key_hint.h
        widgets/pill_dropdown.cpp
        widgets/pill_dropdown.h
        widgets/scopes.h
        widgets/search_box.cpp
        widgets/search_box.h
        widgets/segmented.cpp
        widgets/segmented.h
        widgets/splitter.cpp
        widgets/splitter.h
        widgets/text.cpp
        widgets/text.h
        widgets/tooltip.cpp
        widgets/tooltip.h
        workbench_bars.cpp
        workbench_bars.h
        workbench_commands.cpp
        workbench_commands.h
        workbench_layout.cpp
        workbench_layout.h
        workbench_toolbar.cpp
        workbench_toolbar.h
        workbench_ui.cpp
        workbench_ui.h
    # Public because the module's headers speak in modes, JSON, live sessions and images.
    PUBLIC
        dsb_base
        dsb_core
        dsb_harness
        dsb_image
        dsb_imgui
        dsb_services
    PRIVATE
        dsb_assets
        dsb_controls)

# The private headers, for white-box tests.
add_library(dsb_app_ui_internals INTERFACE)
target_include_directories(dsb_app_ui_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_app_ui_internals INTERFACE dsb_app_ui)
