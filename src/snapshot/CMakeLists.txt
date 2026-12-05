# dsb_snapshot: turns every story into tests. It keeps the baseline images, runs the smoke and
# snapshot checks over stories and modes, and reports the results for CI (JUnit XML) and for
# people (a self-contained HTML report).
dsb_add_library(dsb_snapshot
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/snapshot/snapshot_store.h"
    SOURCES
        snapshot_store.cpp
    PUBLIC
        dsb_image)

# White-box access to the snapshot internals for their unit tests; no library links this.
add_library(dsb_snapshot_internals INTERFACE)
target_include_directories(dsb_snapshot_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_snapshot_internals INTERFACE dsb_snapshot)
