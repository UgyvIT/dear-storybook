# dsb_controls: the Controls panel's editors, drawn with ImGui from a describe::FieldTree.
dsb_add_library(dsb_controls
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/controls/controls.h"
    SOURCES
        control_enum.cpp
        control_enum.h
        control_row.cpp
        control_row.h
        control_scalar.cpp
        control_scalar.h
        control_text.cpp
        control_text.h
        controls_renderer.cpp
        number_format.cpp
        number_format.h
    PUBLIC
        dsb_describe
        dsb_imgui)

# The private headers, for white-box tests.
add_library(dsb_controls_internals INTERFACE)
target_include_directories(dsb_controls_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_controls_internals INTERFACE dsb_controls)
