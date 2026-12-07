# Tests of the build helpers in cmake/.

dsb_add_test(dsb_cmake_tests
    SOURCES
        embed_test.cpp)
dsb_embed_binary(dsb_cmake_tests
    FILE data/embed_sample.bin
    FUNCTION EmbedSample
    NAMESPACE dsb::testing)

# The embed script refuses empty files, which would otherwise compile to an empty array.
add_test(NAME DsbEmbedScript.RejectsEmptyFiles
    COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/data/empty.bin"
        "-DSOURCE=${CMAKE_CURRENT_BINARY_DIR}/empty_embed/empty.cpp"
        "-DHEADER=${CMAKE_CURRENT_BINARY_DIR}/empty_embed/empty.h"
        -DINCLUDE=empty.h
        -DNAMESPACE=dsb::testing
        -DFUNCTION=Empty
        -P "${PROJECT_SOURCE_DIR}/cmake/DsbEmbedScript.cmake")
set_tests_properties(DsbEmbedScript.RejectsEmptyFiles PROPERTIES
    LABELS unit
    PASS_REGULAR_EXPRESSION "refusing to embed the empty file")

# dsb_add_storybook, on a storybook built the way a consumer builds one. Its baselines go into
# the build tree; CTest tests of its own are not wanted here.
set(storybook_snapshots "${CMAKE_CURRENT_BINARY_DIR}/storybook_snapshots")
dsb_add_storybook(dsb_cmake_storybook
    STORIES storybook/hello.stories.cpp
    CONFIG storybook/dearstorybook.json
    SNAPSHOT_DIR "${storybook_snapshots}"
    NO_TESTS)
dsb_target_defaults(dsb_cmake_storybook_stories FOLDER tests)

add_test(NAME DsbStorybook.BakesTheName COMMAND dsb_cmake_storybook --version)
set_tests_properties(DsbStorybook.BakesTheName PROPERTIES
    PASS_REGULAR_EXPRESSION "^dsb_cmake_storybook [0-9]+\\.[0-9]+\\.[0-9]+")

add_test(NAME DsbStorybook.LinksTheStories COMMAND dsb_cmake_storybook list)
set_tests_properties(DsbStorybook.LinksTheStories PROPERTIES
    PASS_REGULAR_EXPRESSION "fixture-hello--default")

# The baked config makes "light" the only test mode: the built-in modes, like the repository's
# config, have dark ones too. The baked snapshot directory, emptied first so that no baseline of
# an earlier run counts, receives the baseline. A pass regular expression sets the exit code
# aside, so the run's own verdict must follow: a run that updated the baseline and then failed
# ends with "FAILED:".
add_test(NAME DsbStorybook.EmptiesTheSnapshotDir
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${storybook_snapshots}")
set_tests_properties(DsbStorybook.EmptiesTheSnapshotDir PROPERTIES
    FIXTURES_SETUP dsb_cmake_storybook_empty)
add_test(NAME DsbStorybook.BakesTheConfig
    COMMAND dsb_cmake_storybook test --update-baselines
            --out "${CMAKE_CURRENT_BINARY_DIR}/storybook_out")
set_tests_properties(DsbStorybook.BakesTheConfig PROPERTIES
    PASS_REGULAR_EXPRESSION "UPDATED +snapshot +fixture-hello--default +light.*\nPASSED: "
    FAIL_REGULAR_EXPRESSION "fixture-hello--default +dark"
    FIXTURES_REQUIRED dsb_cmake_storybook_empty
    FIXTURES_SETUP dsb_cmake_storybook_baseline)
add_test(NAME DsbStorybook.BakesTheSnapshotDir
    COMMAND "${CMAKE_COMMAND}" -E sha256sum
            "${storybook_snapshots}/fixture-hello--default/light-normal-100.png")
set_tests_properties(DsbStorybook.BakesTheSnapshotDir PROPERTIES
    FIXTURES_REQUIRED dsb_cmake_storybook_baseline)

set(call "${CMAKE_CURRENT_SOURCE_DIR}/storybook/CallDsbAddStorybook.cmake")
add_test(NAME DsbStorybook.RequiresStories
    COMMAND "${CMAKE_COMMAND}" "-DMODULE_DIR=${PROJECT_SOURCE_DIR}/cmake"
            "-DARGS=broken|LINK|demo_ui" -P "${call}")
set_tests_properties(DsbStorybook.RequiresStories PROPERTIES
    PASS_REGULAR_EXPRESSION "dsb_add_storybook\\(broken\\): STORIES is required")
add_test(NAME DsbStorybook.RejectsUnknownArguments
    COMMAND "${CMAKE_COMMAND}" "-DMODULE_DIR=${PROJECT_SOURCE_DIR}/cmake"
            "-DARGS=broken|SOURCES|a.stories.cpp" -P "${call}")
# The ';' escaped: CTest would split the expression on it, and pass on "a.stories.cpp" alone.
set_tests_properties(DsbStorybook.RejectsUnknownArguments PROPERTIES
    PASS_REGULAR_EXPRESSION
        "dsb_add_storybook\\(broken\\): unknown arguments: SOURCES\;a\\.stories\\.cpp")

set_tests_properties(
    DsbStorybook.BakesTheName
    DsbStorybook.LinksTheStories
    DsbStorybook.EmptiesTheSnapshotDir
    DsbStorybook.BakesTheConfig
    DsbStorybook.BakesTheSnapshotDir
    DsbStorybook.RequiresStories
    DsbStorybook.RejectsUnknownArguments
    PROPERTIES LABELS unit)
