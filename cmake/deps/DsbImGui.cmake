# Dear ImGui (docking branch), compiled by us as dsb_imgui.
#
# - With DSB_IMGUI_TARGET set, that existing target is used instead (it must be 1.92 or newer,
#   docking branch). Its math and assertions are then the consumer's: snapshots are deterministic
#   only per platform, and a failed IM_ASSERT ends the process.
# - Otherwise ImGui is fetched as sources and compiled without our warning flags (it is not our
#   code) but with strict floating point, because its geometry feeds the snapshots. With
#   DSB_DETERMINISTIC_IMGUI (default ON), every user of imgui.h gets IMGUI_USER_CONFIG
#   "dsb_imconfig.h": portable math and the replaceable assertion hook. The definition is PUBLIC
#   on purpose: all translation units must see the same configuration, or the ImGui structs
#   differ between them.
include_guard(GLOBAL)

include(DsbFetch)

add_subdirectory("${PROJECT_SOURCE_DIR}/third_party/imgui_config"
                 "${PROJECT_BINARY_DIR}/third_party/imgui_config")

if(DSB_IMGUI_TARGET)
    if(NOT TARGET ${DSB_IMGUI_TARGET})
        message(FATAL_ERROR "DSB_IMGUI_TARGET is '${DSB_IMGUI_TARGET}', which is not a target")
    endif()
    message(STATUS "DearStorybook: using the existing Dear ImGui target ${DSB_IMGUI_TARGET}; "
                   "snapshots are deterministic per platform only")
    add_library(dsb_imgui INTERFACE)
    target_link_libraries(dsb_imgui INTERFACE ${DSB_IMGUI_TARGET})
    add_library(DearStorybook::imgui ALIAS dsb_imgui)
    return()
endif()

dsb_declare_dependency(imgui
    URL "https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1-docking.tar.gz"
    SHA256 "055a0b9023905e7ad9c0852706a7b19ca4cc8a34e56f4b25732edb9d8efda961")
FetchContent_MakeAvailable(imgui)

add_library(dsb_imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp")
add_library(DearStorybook::imgui ALIAS dsb_imgui)
target_include_directories(dsb_imgui SYSTEM PUBLIC
    "$<BUILD_INTERFACE:${imgui_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${imgui_SOURCE_DIR}/misc/cpp>"
    "$<INSTALL_INTERFACE:${DSB_INSTALL_IMGUI_INCLUDEDIR}>")
set_target_properties(dsb_imgui PROPERTIES EXPORT_NAME imgui)
target_compile_features(dsb_imgui PUBLIC cxx_std_20)
set_target_properties(dsb_imgui PROPERTIES FOLDER third_party)
dsb_target_deterministic_fp(dsb_imgui)

if(DSB_DETERMINISTIC_IMGUI)
    target_compile_definitions(dsb_imgui PUBLIC IMGUI_USER_CONFIG="dsb_imconfig.h")
    target_link_libraries(dsb_imgui PUBLIC dsb_imgui_config)
endif()
