# dsb_image: RGBA images, pixel operations, PNG and perceptual comparison. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/image")

dsb_add_library(dsb_image DETERMINISTIC
    HEADERS
        "${inc}/diff.h"
        "${inc}/image.h"
        "${inc}/ops.h"
        "${inc}/png.h"
    SOURCES
        diff.cpp
        diff_antialias.cpp
        diff_antialias.h
        diff_yiq.h
        image.cpp
        ops.cpp
        png.cpp
        stb_config.h
        stb_impl.cpp
    PUBLIC
        dsb_base
    PRIVATE
        $<BUILD_INTERFACE:dsb_stb>)
