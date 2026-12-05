# dsb_imgui_config: what the Dear ImGui that DearStorybook builds is configured with, and which
# no ImGui header is needed for: the IMGUI_USER_CONFIG header, portable math and the assertion
# hook. Our own code, so it gets the project's warnings and clang-tidy, plus strict floating
# point because the math must be bit-identical everywhere.
add_library(dsb_imgui_config STATIC
    dsb_det_exp_log.cpp
    dsb_det_math_detail.h
    dsb_det_trig.cpp
    dsb_imgui_support.cpp)
add_library(DearStorybook::imgui_config ALIAS dsb_imgui_config)
set_target_properties(dsb_imgui_config PROPERTIES EXPORT_NAME imgui_config)
target_sources(dsb_imgui_config PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        dsb_det_math.h
        dsb_imconfig.h
        dsb_imgui_support.h)
dsb_target_defaults(dsb_imgui_config FOLDER third_party)
dsb_target_deterministic_fp(dsb_imgui_config)
