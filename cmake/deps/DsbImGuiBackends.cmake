# Dear ImGui's SDL3 platform backend and OpenGL 3 renderer backend, compiled by us as
# dsb_imgui_backends for the graphical workbench (DSB_BUILD_GUI only).
#
# They come from the same fetched sources as dsb_imgui, so their version always matches, and are
# compiled like it: without our warning flags (not our code), with its IMGUI_USER_CONFIG, which
# reaches them through dsb_imgui. Unlike dsb_imgui they need no strict floating point, because
# nothing they compute ends up in a snapshot. The OpenGL backend loads OpenGL itself at run time
# (its bundled loader), so no OpenGL library is linked.
include_guard(GLOBAL)

include(DsbImGui)
include(DsbSDL3)

if(DSB_IMGUI_TARGET)
    message(FATAL_ERROR
        "DSB_BUILD_GUI needs the Dear ImGui that DearStorybook fetches, because the GUI's "
        "backends are compiled from the same sources, but DSB_IMGUI_TARGET is set to "
        "'${DSB_IMGUI_TARGET}'. Configure with -DDSB_BUILD_GUI=OFF or leave DSB_IMGUI_TARGET empty.")
endif()

FetchContent_GetProperties(imgui SOURCE_DIR _dsb_imgui_source_dir)

add_library(dsb_imgui_backends STATIC
    "${_dsb_imgui_source_dir}/backends/imgui_impl_opengl3.cpp"
    "${_dsb_imgui_source_dir}/backends/imgui_impl_sdl3.cpp")
add_library(DearStorybook::imgui_backends ALIAS dsb_imgui_backends)
target_include_directories(dsb_imgui_backends SYSTEM PUBLIC
    "$<BUILD_INTERFACE:${_dsb_imgui_source_dir}/backends>")
target_link_libraries(dsb_imgui_backends
    PUBLIC dsb_imgui
    PRIVATE SDL3::SDL3 ${CMAKE_DL_LIBS})
target_compile_features(dsb_imgui_backends PUBLIC cxx_std_20)
set_target_properties(dsb_imgui_backends PROPERTIES FOLDER third_party EXPORT_NAME imgui_backends)
