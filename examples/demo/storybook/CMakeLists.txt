# demo_storybook: documents and tests the demo component library. It is built with
# dsb_add_storybook, exactly as an application builds its own storybook, and reads the
# repository's dearstorybook.json.
dsb_add_storybook(demo_storybook
    STORIES
        stories/Alert.stories.cpp
        stories/Avatar.stories.cpp
        stories/Button.stories.cpp
        stories/Calendar.stories.cpp
        stories/Card.stories.cpp
        stories/Checkbox.stories.cpp
        stories/DataTable.stories.cpp
        stories/DataTableRows.cpp
        stories/DataTableRows.h
        stories/EmptyState.stories.cpp
        stories/ProgressBar.stories.cpp
        stories/RadioGroup.stories.cpp
        stories/Select.stories.cpp
        stories/Slider.stories.cpp
        stories/StatusBadge.stories.cpp
        stories/Switch.stories.cpp
        stories/Tabs.stories.cpp
        stories/TextField.stories.cpp
    ADAPTER
        DemoAdapter.cpp
        DemoFonts.cpp
        DemoFonts.h
        DemoModes.cpp
        DemoModes.h
    LINK
        demo_ui
        DearStorybook::assets
    CONFIG "${PROJECT_SOURCE_DIR}/dearstorybook.json")
dsb_target_defaults(demo_storybook_stories FOLDER demo)
