# dsb_snapshot: turns every story into tests. It keeps the baseline images, runs the smoke and
# snapshot checks over stories and modes, and reports the results for CI (JUnit XML) and for
# people (a self-contained HTML report).
dsb_add_library(dsb_snapshot
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/evidence.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/html_report.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/junit_report.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/snapshot_store.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/test_runner.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/test_types.h"
    SOURCES
        evidence.cpp
        html_case.cpp
        html_case.h
        html_page.cpp
        html_page.h
        html_report.cpp
        html_template.h
        junit_report.cpp
        report_images.cpp
        report_images.h
        smoke_check.cpp
        smoke_check.h
        snapshot_check.cpp
        snapshot_check.h
        snapshot_store.cpp
        test_plan.cpp
        test_runner.cpp
        test_types.cpp
        xml_escape.cpp
        xml_escape.h
    PUBLIC
        dsb_core
        dsb_harness
        dsb_image)

# White-box access to the snapshot internals for their unit tests; no library links this.
add_library(dsb_snapshot_internals INTERFACE)
target_include_directories(dsb_snapshot_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_snapshot_internals INTERFACE dsb_snapshot)
