# dsb_controls: the Controls panel's editors, drawn with ImGui from a describe::FieldTree.
dsb_add_library(dsb_controls
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/controls/controls.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/controls/touch_claim.h"
    SOURCES
        control_color.cpp
        control_color.h
        control_context.h
        control_element.cpp
        control_element.h
        control_enum.cpp
        control_enum.h
        control_group.cpp
        control_group.h
        control_icons.cpp
        control_icons.h
        control_list.cpp
        control_list.h
        control_optional.cpp
        control_optional.h
        control_row.cpp
        control_row.h
        control_scalar.cpp
        control_scalar.h
        control_text.cpp
        control_text.h
        controls_renderer.cpp
        field_rows.cpp
        field_rows.h
        number_format.cpp
        number_format.h
        structural_edit.cpp
        structural_edit.h
        touch_claim.cpp
    PUBLIC
        dsb_describe
        dsb_imgui)

# The private headers, for white-box tests.
add_library(dsb_controls_internals INTERFACE)
target_include_directories(dsb_controls_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_controls_internals INTERFACE dsb_controls)
