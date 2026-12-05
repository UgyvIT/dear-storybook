# dsb_describe: the Describe contract (field model, reflection) and everything derived from it:
# JSON args, JSON Schema, C++ snippets, documentation rows. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/describe")

dsb_add_library(dsb_describe
    HEADERS
        "${inc}/enum_traits.h"
        "${inc}/field.h"
        "${inc}/field_builder.h"
        "${inc}/field_kind.h"
        "${inc}/field_meta.h"
        "${inc}/field_value.h"
    SOURCES
        enum_traits.cpp
        field.cpp
        field_builder.cpp
    PUBLIC
        dsb_base
        magic_enum::magic_enum)
