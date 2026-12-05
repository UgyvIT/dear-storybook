dsb_add_test(dsb_snapshot_tests
    SOURCES
        snapshot_store_test.cpp
    LIBRARIES
        dsb_core
        dsb_snapshot_internals)
