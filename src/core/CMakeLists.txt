# dsb_core: the story model (components, stories, args), modes and the registry. No ImGui
# include in its public headers except where a story author's code needs one.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/core")

dsb_add_library(dsb_core
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/dsb.h"
        "${inc}/args_instance.h"
        "${inc}/budget.h"
        "${inc}/component.h"
        "${inc}/component_model.h"
        "${inc}/ctx.h"
        "${inc}/decorators.h"
        "${inc}/enum_helpers.h"
        "${inc}/extra_stories.h"
        "${inc}/forced_state.h"
        "${inc}/host_adapter.h"
        "${inc}/mode.h"
        "${inc}/mode_matrix.h"
        "${inc}/mode_parser.h"
        "${inc}/play.h"
        "${inc}/registry.h"
        "${inc}/snapshot_options.h"
        "${inc}/story.h"
    SOURCES
        args_instance.cpp
        decorators.cpp
        extra_stories.cpp
        forced_state.cpp
        host_adapter.cpp
        mode.cpp
        mode_format.cpp
        mode_matrix.cpp
        mode_parser.cpp
        mode_token_reader.cpp
        mode_tokens.cpp
        mode_tokens.h
        registry.cpp
    PUBLIC
        dsb_base
        dsb_describe)
