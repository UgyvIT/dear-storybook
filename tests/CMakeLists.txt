# DearStorybook test suite. See docs/visual-testing.md for the snapshot workflow and
# CONTRIBUTING.md for the label conventions.

include(DsbGoogleTest)
include(DsbTesting)

add_subdirectory(support)
add_subdirectory(unit)
add_subdirectory(layering)
add_subdirectory(web)
if(DSB_INSTALL)
    add_subdirectory(install)
endif()
if(TARGET demo_storybook)
    add_subdirectory(bench)
    add_subdirectory(cli)
    add_subdirectory(integration)
    add_subdirectory(mcp)
endif()
