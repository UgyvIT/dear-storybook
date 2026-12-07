# Tests of the demo component library: the theme's contrast and metrics, and how the components
# behave in a real Dear ImGui context. How they look is covered by the demo storybook.
dsb_add_test(demo_ui_tests
    SOURCES
        alert_test.cpp
        avatar_test.cpp
        button_test.cpp
        calendar_dates_test.cpp
        calendar_nav_test.cpp
        calendar_test.cpp
        card_test.cpp
        checkbox_test.cpp
        component_harness.h
        data_table_test.cpp
        draw_test.cpp
        empty_state_test.cpp
        progress_bar_test.cpp
        radio_group_test.cpp
        select_test.cpp
        slider_test.cpp
        slider_value_test.cpp
        status_badge_test.cpp
        switch_test.cpp
        tabs_test.cpp
        text_field_test.cpp
        theme_metrics_test.cpp
        theme_palette_test.cpp
        theme_style_test.cpp
    LIBRARIES
        demo_ui
        dsb_test_render_support)
# The calendar's date arithmetic and the text fitting are tested through their private headers.
target_include_directories(demo_ui_tests PRIVATE "${PROJECT_SOURCE_DIR}/examples/demo/ui/src")
