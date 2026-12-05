# Tests of the demo component library: the theme's contrast and metrics, and how the components
# behave in a real Dear ImGui context. How they look is covered by the demo storybook.
dsb_add_test(demo_ui_tests
    SOURCES
        alert_test.cpp
        avatar_test.cpp
        button_test.cpp
        card_test.cpp
        checkbox_test.cpp
        component_harness.h
        data_table_test.cpp
        empty_state_test.cpp
        progress_bar_test.cpp
        radio_group_test.cpp
        select_test.cpp
        slider_test.cpp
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
