# dsb_core: the story model (components, stories, args), modes and the registry. No ImGui
# include in its public headers except where a story author's code needs one.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/core")

dsb_add_library(dsb_core
    HEADERS
        "${inc}/mode.h"
    SOURCES
        mode.cpp
    PUBLIC
        dsb_base
        dsb_describe)
