# dsb_base: vocabulary types and portable utilities shared by every other module. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/base")

dsb_add_library(dsb_base
    HEADERS
        "${inc}/error.h"
        "${inc}/expected.h"
        "${inc}/glob.h"
        "${inc}/json.h"
        "${inc}/log.h"
        "${inc}/slug.h"
        "${inc}/strings.h"
        "${inc}/suggest.h"
        "${inc}/utf8.h"
    SOURCES
        error.cpp
        expected.cpp
        glob.cpp
        json.cpp
        json_object_reader.cpp
        log.cpp
        slug.cpp
        strings.cpp
        suggest.cpp
        transliteration.cpp
        transliteration.h
        utf8.cpp
    PUBLIC
        nlohmann_json::nlohmann_json)
