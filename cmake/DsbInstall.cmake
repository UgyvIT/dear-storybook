# Install rules and the CMake package of DearStorybook (DSB_INSTALL).
#
# Include this module before src/, so that the libraries know where their headers go, and call
# dsb_install() after it. What is installed:
#
# - every DearStorybook library (the static libraries, the interface targets DearStorybook::dsb
#   and DearStorybook::workbench), exported as DearStorybook::<name>, the names their aliases
#   have in the build tree;
# - the public headers under include/dsb/, and Dear ImGui's headers and configuration under
#   include/dearstorybook/imgui/, so that they never clash with another ImGui on the system;
# - main.cpp, which DearStorybook::workbench compiles into each storybook executable;
# - DearStorybookConfig.cmake, its version file, and the dsb_add_storybook() module with the
#   web page template it uses under Emscripten.
#
# A consumer then writes
#
#     find_package(DearStorybook 0.1 CONFIG REQUIRED)   # or COMPONENTS GUI
#     dsb_add_storybook(my_storybook STORIES ... LINK my_ui)
#
# Fetched dependencies that appear in the export (nlohmann_json, magic_enum and, with the GUI,
# SDL3) install their own packages into the same prefix, and the config finds them there.
# Header-only build dependencies (CLI11, stb) are linked through $<BUILD_INTERFACE:...> and
# are not installed.
include_guard(GLOBAL)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(DSB_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/DearStorybook" CACHE STRING
    "Where the DearStorybook CMake package is installed, relative to the prefix")
mark_as_advanced(DSB_INSTALL_CMAKEDIR)
set(DSB_INSTALL_IMGUI_INCLUDEDIR "${CMAKE_INSTALL_INCLUDEDIR}/dearstorybook/imgui")
set(DSB_INSTALL_DATADIR "${CMAKE_INSTALL_DATADIR}/dearstorybook")

set(_dsb_install_component DearStorybook_Development)

# Dear ImGui's public headers, from the fetched sources dsb_imgui is compiled from.
function(_dsb_install_imgui_headers)
    FetchContent_GetProperties(imgui SOURCE_DIR source)
    install(FILES
        "${source}/imconfig.h"
        "${source}/imgui.h"
        "${source}/imgui_internal.h"
        "${source}/imstb_rectpack.h"
        "${source}/imstb_textedit.h"
        "${source}/imstb_truetype.h"
        "${source}/misc/cpp/imgui_stdlib.h"
        DESTINATION "${DSB_INSTALL_IMGUI_INCLUDEDIR}"
        COMPONENT ${_dsb_install_component})
endfunction()

function(_dsb_install_package)
    set(build_dir "${PROJECT_BINARY_DIR}/package")
    set(DSB_PACKAGE_GUI ${DSB_BUILD_GUI})
    configure_package_config_file(
        "${PROJECT_SOURCE_DIR}/cmake/DearStorybookConfig.cmake.in"
        "${build_dir}/DearStorybookConfig.cmake"
        INSTALL_DESTINATION "${DSB_INSTALL_CMAKEDIR}")
    # 0.x: a minor version may break the API, so only the same minor version is compatible.
    write_basic_package_version_file("${build_dir}/DearStorybookConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMinorVersion)
    install(EXPORT DearStorybookTargets
        NAMESPACE DearStorybook::
        DESTINATION "${DSB_INSTALL_CMAKEDIR}"
        COMPONENT ${_dsb_install_component})
    install(FILES
        "${build_dir}/DearStorybookConfig.cmake"
        "${build_dir}/DearStorybookConfigVersion.cmake"
        "${PROJECT_SOURCE_DIR}/cmake/DsbStorybook.cmake"
        "${PROJECT_SOURCE_DIR}/cmake/DsbDeterminism.cmake"
        "${PROJECT_SOURCE_DIR}/cmake/DsbWeb.cmake"
        "${PROJECT_SOURCE_DIR}/cmake/DsbStorybookInfo.cpp.in"
        DESTINATION "${DSB_INSTALL_CMAKEDIR}"
        COMPONENT ${_dsb_install_component})
    install(FILES "${PROJECT_SOURCE_DIR}/cmake/web/shell.html"
        DESTINATION "${DSB_INSTALL_CMAKEDIR}/web"
        COMPONENT ${_dsb_install_component})
endfunction()

function(dsb_install)
    if(DSB_IMGUI_TARGET)
        message(FATAL_ERROR
            "DSB_INSTALL installs the Dear ImGui that DearStorybook builds, but DSB_IMGUI_TARGET "
            "is set to '${DSB_IMGUI_TARGET}'. Configure with -DDSB_INSTALL=OFF, or leave "
            "DSB_IMGUI_TARGET empty.")
    endif()
    get_property(libraries GLOBAL PROPERTY DSB_LIBRARIES)
    set(targets dsb_config dsb dsb_workbench dsb_imgui ${libraries})
    if(TARGET dsb_imgui_backends)
        list(APPEND targets dsb_imgui_backends)
    endif()
    install(TARGETS ${targets}
        EXPORT DearStorybookTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT ${_dsb_install_component}
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT ${_dsb_install_component}
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT ${_dsb_install_component}
        FILE_SET HEADERS
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" COMPONENT ${_dsb_install_component})
    # Its headers are ImGui's configuration, so they go next to ImGui's.
    install(TARGETS dsb_imgui_config
        EXPORT DearStorybookTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT ${_dsb_install_component}
        FILE_SET HEADERS
            DESTINATION "${DSB_INSTALL_IMGUI_INCLUDEDIR}" COMPONENT ${_dsb_install_component})
    install(FILES "${PROJECT_SOURCE_DIR}/src/main/main.cpp"
        DESTINATION "${DSB_INSTALL_DATADIR}"
        COMPONENT ${_dsb_install_component})
    _dsb_install_imgui_headers()
    _dsb_install_package()
endfunction()
