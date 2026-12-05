# dsb_base: vocabulary types and portable utilities shared by every other module. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/base")

dsb_add_library(dsb_base
    HEADERS
        "${inc}/error.h"
        "${inc}/expected.h"
    SOURCES
        error.cpp
        expected.cpp)
