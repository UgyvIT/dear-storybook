# dsb_core: the story model (components, stories, args), modes and the registry. No ImGui
# include in its public headers except where a story author's code needs one.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/core")

dsb_add_library(dsb_core
    HEADERS
        "${inc}/ctx.h"
        "${inc}/forced_state.h"
        "${inc}/host_adapter.h"
        "${inc}/mode.h"
        "${inc}/mode_matrix.h"
        "${inc}/mode_parser.h"
    SOURCES
        forced_state.cpp
        host_adapter.cpp
        mode.cpp
        mode_format.cpp
        mode_matrix.cpp
        mode_parser.cpp
        mode_token_reader.cpp
        mode_tokens.cpp
        mode_tokens.h
    PUBLIC
        dsb_base
        dsb_describe)
