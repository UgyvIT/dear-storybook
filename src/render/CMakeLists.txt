# dsb_render: a software rasterizer for ImDrawData. Integer coverage (24.8 fixed point, top-left
# rule) and integer blending make the pixels identical on every platform.
dsb_add_library(dsb_render DETERMINISTIC
    SOURCES
        blend.h
        fixed_point.h
        sampler.cpp
        sampler.h
        scissor.cpp
        scissor.h
        triangle_raster.cpp
        triangle_raster.h
        triangle_setup.cpp
        triangle_setup.h
    PUBLIC
        dsb_image)

# White-box access to the rasterizer stages for their unit tests; no library links this.
add_library(dsb_render_internals INTERFACE)
target_include_directories(dsb_render_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_render_internals INTERFACE dsb_render)
