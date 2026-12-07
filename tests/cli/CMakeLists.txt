# Script tests of the real command line. RunCli.cmake runs demo_storybook the way a developer or
# a CI job does and checks exit codes, output against goldens, and the files it writes.
set(cases
    PrintsTheVersion
    ListsTheStories
    ListsTheStoriesAsJson
    PrintsTheSchema
    GuiOpensAndCloses
    GuiRejectsAnUnknownStory
    ShotMatchesTheBaseline
    RejectsAnUnknownStory
    RejectsAnUnknownOption
    TestPassesOnACopyOfTheBaselines
    TestFailsOnAChangedBaseline
    UpdateWritesMissingBaselines)

foreach(case IN LISTS cases)
    add_test(NAME Cli.${case}
        COMMAND "${CMAKE_COMMAND}"
            "-DCASE=${case}"
            "-DSTORYBOOK=$<TARGET_FILE:demo_storybook>"
            "-DSNAPSHOT_DIR=${PROJECT_SOURCE_DIR}/examples/demo/storybook/__snapshots__"
            "-DGOLDEN_DIR=${PROJECT_SOURCE_DIR}/tests/golden/cli/demo"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/work/${case}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/RunCli.cmake")
    # The offscreen driver keeps the gui cases from ever opening a window on the desktop, and a
    # settings directory of their own from saving workbench settings into the developer's: the
    # variable each system finds it by (src/app_ui/settings_directory.cpp).
    set(config "${CMAKE_CURRENT_BINARY_DIR}/work/${case}/config")
    set(environment "SDL_VIDEO_DRIVER=offscreen")
    if(WIN32)
        list(APPEND environment "APPDATA=${config}")
    elseif(APPLE)
        list(APPEND environment "HOME=${config}")
    else()
        list(APPEND environment "XDG_CONFIG_HOME=${config}")
    endif()
    set_tests_properties(Cli.${case} PROPERTIES
        LABELS cli
        ENVIRONMENT "${environment}")
endforeach()
# Only the gui case skips, on a machine that cannot open its window. A failing case shows what
# the storybook printed, which must not turn its failure into a skip.
set_tests_properties(Cli.GuiOpensAndCloses PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP: ")
