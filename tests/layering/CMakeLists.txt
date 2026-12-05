# Dependency rules between parts of the source tree, checked by reading the sources. They run
# with the other tests instead of in a hosted CI job, so every developer runs them locally.
set(check "${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake")

# The demo component library stands for an application's own UI library: it must build against
# Dear ImGui alone, without DearStorybook.
add_test(NAME Layering.DemoUiHasNoDearStorybookIncludes
    COMMAND "${CMAKE_COMMAND}"
        "-DDIRECTORY=${PROJECT_SOURCE_DIR}/examples/demo/ui"
        "-DFORBIDDEN=^dsb/"
        "-DREASON=demo_ui depends on Dear ImGui only"
        -P "${check}")

# The check must catch a violation, or a passing run of the test above proves nothing.
add_test(NAME Layering.CheckReportsForbiddenIncludes
    COMMAND "${CMAKE_COMMAND}"
        "-DDIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}/data/violation"
        "-DFORBIDDEN=^dsb/"
        "-DREASON=test data"
        -P "${check}")
set_tests_properties(Layering.CheckReportsForbiddenIncludes PROPERTIES
    PASS_REGULAR_EXPRESSION "uses_dsb.h: #include \"dsb/dsb.h\"")

set_tests_properties(
    Layering.DemoUiHasNoDearStorybookIncludes
    Layering.CheckReportsForbiddenIncludes
    PROPERTIES LABELS unit)
