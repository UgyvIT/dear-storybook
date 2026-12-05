# dsb_image: RGBA images, pixel operations, PNG and perceptual comparison. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/image")

dsb_add_library(dsb_image
    HEADERS
        "${inc}/image.h"
        "${inc}/ops.h"
        "${inc}/png.h"
    SOURCES
        image.cpp
        ops.cpp
        png.cpp
        stb_config.h
        stb_impl.cpp
    PUBLIC
        dsb_base
    PRIVATE
        $<BUILD_INTERFACE:dsb_stb>)
