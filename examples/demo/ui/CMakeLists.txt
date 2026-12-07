# demo_ui: the demo component library, written the way an application's own UI library would
# be. It depends on Dear ImGui alone: no DearStorybook header may appear here, which the
# `Layering.DemoUiHasNoDearStorybookIncludes` test checks. Fonts come from the host application
# through demo::ui::ThemeFonts.
add_library(demo_ui STATIC
    src/Alert.cpp
    src/Avatar.cpp
    src/Button.cpp
    src/Calendar.cpp
    src/CalendarCell.cpp
    src/CalendarCell.h
    src/CalendarDates.cpp
    src/CalendarDates.h
    src/CalendarGrid.h
    src/CalendarNav.cpp
    src/CalendarNav.h
    src/Card.cpp
    src/Checkbox.cpp
    src/Color.cpp
    src/Color.h
    src/DataTable.cpp
    src/DataTableParts.cpp
    src/DataTableParts.h
    src/Draw.cpp
    src/Draw.h
    src/EmptyState.cpp
    src/Field.cpp
    src/Field.h
    src/ProgressBar.cpp
    src/ProgressValue.cpp
    src/ProgressValue.h
    src/RadioGroup.cpp
    src/Schemes.cpp
    src/Schemes.h
    src/Select.cpp
    src/Slider.cpp
    src/SliderValue.cpp
    src/SliderValue.h
    src/StatusBadge.cpp
    src/Switch.cpp
    src/Tabs.cpp
    src/TextField.cpp
    src/Theme.cpp
    src/ThemeBuilders.h
    src/ThemeMetrics.cpp
    src/ThemePalette.cpp
    src/ThemeStyle.cpp
    src/Toggle.cpp
    src/Toggle.h
    src/ToneIcon.cpp
    src/ToneIcon.h)
add_library(Demo::ui ALIAS demo_ui)
target_sources(demo_ui PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
        include/demo/ui/Alert.h
        include/demo/ui/Avatar.h
        include/demo/ui/Button.h
        include/demo/ui/Calendar.h
        include/demo/ui/Card.h
        include/demo/ui/Checkbox.h
        include/demo/ui/DataTable.h
        include/demo/ui/Density.h
        include/demo/ui/EmptyState.h
        include/demo/ui/Metrics.h
        include/demo/ui/Palette.h
        include/demo/ui/ProgressBar.h
        include/demo/ui/RadioGroup.h
        include/demo/ui/Select.h
        include/demo/ui/Size.h
        include/demo/ui/Slider.h
        include/demo/ui/StatusBadge.h
        include/demo/ui/Switch.h
        include/demo/ui/Tabs.h
        include/demo/ui/TextField.h
        include/demo/ui/Theme.h
        include/demo/ui/Tokens.h
        include/demo/ui/Tone.h)
target_include_directories(demo_ui PRIVATE src)
target_link_libraries(demo_ui PUBLIC DearStorybook::imgui)
dsb_target_defaults(demo_ui FOLDER demo)
# Components draw geometry that ends up in snapshots, which must match on every machine.
dsb_target_deterministic_fp(demo_ui)
