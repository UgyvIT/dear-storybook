# dsb_base: vocabulary types and portable utilities shared by every other module. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/base")

dsb_add_library(dsb_base
    HEADERS
        "${inc}/base64.h"
        "${inc}/error.h"
        "${inc}/expected.h"
        "${inc}/file_io.h"
        "${inc}/glob.h"
        "${inc}/json.h"
        "${inc}/log.h"
        "${inc}/random.h"
        "${inc}/sha256.h"
        "${inc}/slug.h"
        "${inc}/strings.h"
        "${inc}/suggest.h"
        "${inc}/type_name.h"
        "${inc}/utf8.h"
    SOURCES
        base64.cpp
        error.cpp
        expected.cpp
        file_io.cpp
        glob.cpp
        json.cpp
        json_object_reader.cpp
        log.cpp
        random.cpp
        sha256.cpp
        slug.cpp
        strings.cpp
        suggest.cpp
        transliteration.cpp
        transliteration.h
        utf8.cpp
    PUBLIC
        nlohmann_json::nlohmann_json)
