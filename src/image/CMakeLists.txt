# dsb_image: RGBA images, pixel operations, PNG and perceptual comparison. No ImGui.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/image")

dsb_add_library(dsb_image
    HEADERS
        "${inc}/image.h"
        "${inc}/ops.h"
    SOURCES
        image.cpp
        ops.cpp
    PUBLIC
        dsb_base)
