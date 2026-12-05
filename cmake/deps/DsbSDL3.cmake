# SDL3: the window, OpenGL context and input of the graphical workbench (DSB_BUILD_GUI only).
#
# - With DSB_USE_SYSTEM_DEPS, an installed SDL3 (3.2 or newer) is used when found.
# - Otherwise a pinned release is compiled as a static library with only what a windowed OpenGL
#   application needs: the video and events subsystems. Audio, camera, GPU, the 2D renderer,
#   joystick, haptic, HIDAPI, sensors, power, dialogs, the tray, Vulkan and KMS/DRM are off,
#   which keeps the build small. (SDL still compiles its joystick API with a dummy backend, so
#   the gamepad calls of Dear ImGui's SDL3 backend link and simply find no gamepads.)
# - On Linux and the BSDs SDL needs the development files of a desktop video backend. They are
#   probed before SDL configures, so that a missing package fails early with a message naming
#   it, and X11 and Wayland are each enabled only when usable. The offscreen driver (EGL, no
#   window on the desktop) is always compiled; the GUI tests run on it.
#
# Defines SDL3::SDL3.
include_guard(GLOBAL)

include(DsbFetch)

# Sets <out_options> to the SDL options of the X11 backend as NAME=VALUE: SDL_X11, and one option
# per optional X extension, ON only when its development files exist (SDL 3.4 fails on an
# enabled extension it cannot find instead of leaving it out).
function(_dsb_sdl3_probe_x11 out_options)
    find_package(X11 QUIET)
    if(NOT X11_FOUND OR NOT X11_Xext_FOUND)
        set(${out_options} SDL_X11=OFF PARENT_SCOPE)
        return()
    endif()
    find_file(DSB_X11_XDBE_HEADER NAMES X11/extensions/Xdbe.h HINTS ${X11_INCLUDE_DIR})
    find_file(DSB_X11_XINPUT2_HEADER NAMES X11/extensions/XInput2.h HINTS ${X11_INCLUDE_DIR})
    set(have_xinput2 OFF)
    if(X11_Xi_FOUND AND DSB_X11_XINPUT2_HEADER)
        set(have_xinput2 ON)
    endif()
    # SDL option suffix, then the condition under which SDL can build it.
    set(extensions
        XCURSOR "X11_Xcursor_FOUND"
        XDBE "DSB_X11_XDBE_HEADER"
        XINPUT "have_xinput2"
        XFIXES "X11_Xfixes_FOUND AND have_xinput2"
        XRANDR "X11_Xrandr_FOUND"
        XSCRNSAVER "X11_Xss_FOUND"
        XSHAPE "X11_Xshape_FOUND"
        XSYNC "X11_XSync_FOUND"
        XTEST "X11_Xtst_FOUND")
    set(options SDL_X11=ON)
    set(missing)
    while(extensions)
        list(POP_FRONT extensions name condition)
        string(REPLACE " " ";" condition "${condition}")
        if(${condition})
            list(APPEND options SDL_X11_${name}=ON)
        else()
            list(APPEND options SDL_X11_${name}=OFF)
            list(APPEND missing ${name})
        endif()
    endwhile()
    if(missing)
        list(JOIN missing ", " missing)
        message(STATUS "DearStorybook: SDL3 X11 backend without the optional extensions "
                       "${missing} (their development files are missing)")
    endif()
    set(${out_options} ${options} PARENT_SCOPE)
endfunction()

# Sets <out_options> to SDL_WAYLAND=ON when everything SDL's Wayland backend needs is present,
# SDL_WAYLAND=OFF otherwise, and <out_missing> to what is missing.
function(_dsb_sdl3_probe_wayland out_options out_missing)
    set(missing)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        foreach(module IN ITEMS "wayland-client>=1.18" wayland-egl wayland-cursor egl
                                "xkbcommon>=0.5.0")
            string(MAKE_C_IDENTIFIER "_dsb_sdl3_${module}" prefix)
            pkg_check_modules(${prefix} QUIET "${module}")
            if(NOT ${prefix}_FOUND)
                list(APPEND missing "${module}")
            endif()
        endforeach()
    else()
        list(APPEND missing pkg-config)
    endif()
    find_program(DSB_WAYLAND_SCANNER NAMES wayland-scanner)
    if(NOT DSB_WAYLAND_SCANNER)
        list(APPEND missing wayland-scanner)
    endif()
    if(missing)
        set(${out_options} SDL_WAYLAND=OFF PARENT_SCOPE)
    else()
        set(${out_options} SDL_WAYLAND=ON PARENT_SCOPE)
    endif()
    list(JOIN missing ", " missing)
    set(${out_missing} "${missing}" PARENT_SCOPE)
endfunction()

# Sets <out_options> to the SDL video backend options for this machine, and fails with the
# packages to install when SDL would have no way to open a window or no OpenGL headers.
function(_dsb_sdl3_probe_video_backends out_options)
    _dsb_sdl3_probe_x11(x11_options)
    _dsb_sdl3_probe_wayland(wayland_options wayland_missing)
    if("SDL_X11=OFF" IN_LIST x11_options AND "SDL_WAYLAND=OFF" IN_LIST wayland_options)
        message(FATAL_ERROR
            "DSB_BUILD_GUI is ON, but SDL3 would have no video backend: neither the X11 nor the "
            "Wayland development files were found. Install one of\n"
            "  X11:     libx11-dev libxext-dev (Debian, Ubuntu) or libX11-devel libXext-devel "
            "(Fedora)\n"
            "  Wayland: libwayland-dev libwayland-bin libxkbcommon-dev libegl-dev (Debian, Ubuntu)"
            " or wayland-devel libxkbcommon-devel mesa-libEGL-devel (Fedora)\n"
            "or configure without the GUI: -DDSB_BUILD_GUI=OFF (preset dev-headless).")
    endif()
    find_path(DSB_OPENGL_HEADERS_DIR NAMES GL/glext.h)
    if(NOT DSB_OPENGL_HEADERS_DIR)
        message(FATAL_ERROR
            "DSB_BUILD_GUI is ON, but the OpenGL headers (GL/gl.h, GL/glext.h) were not found. "
            "Install libgl-dev (Debian, Ubuntu) or mesa-libGL-devel (Fedora), or configure "
            "without the GUI: -DDSB_BUILD_GUI=OFF (preset dev-headless).")
    endif()
    if(wayland_missing)
        set(wayland_missing " (missing ${wayland_missing})")
    endif()
    list(GET x11_options 0 x11)
    message(STATUS
        "DearStorybook: SDL3 video backends: ${x11}, ${wayland_options}${wayland_missing}")
    set(${out_options} ${x11_options} ${wayland_options} PARENT_SCOPE)
endfunction()

if(DSB_USE_SYSTEM_DEPS)
    find_package(SDL3 3.2 CONFIG QUIET)
    if(SDL3_FOUND)
        message(STATUS "DearStorybook: using the installed SDL3 ${SDL3_VERSION}")
        return()
    endif()
endif()

set(_dsb_sdl3_video_options)
if(UNIX AND NOT APPLE AND NOT ANDROID AND NOT EMSCRIPTEN)
    _dsb_sdl3_probe_video_backends(_dsb_sdl3_video_options)
endif()

dsb_declare_dependency(SDL3
    URL "https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz"
    SHA256 "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"
    INSTALLED)

block()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
    set(SDL_TEST_LIBRARY OFF)
    set(SDL_TESTS OFF)
    set(SDL_EXAMPLES OFF)
    set(SDL_INSTALL ${DSB_INSTALL})  # the installed package links it
    set(SDL_UNINSTALL OFF)
    foreach(subsystem IN ITEMS AUDIO CAMERA GPU RENDER JOYSTICK HAPTIC HIDAPI POWER SENSOR
                               DIALOG TRAY)
        set(SDL_${subsystem} OFF)
    endforeach()
    set(SDL_VULKAN OFF)
    set(SDL_KMSDRM OFF)
    set(SDL_LIBUDEV OFF)  # device hotplug for joysticks, which are off
    foreach(option IN LISTS _dsb_sdl3_video_options)
        string(REPLACE "=" ";" option "${option}")
        set(${option})
    endforeach()
    FetchContent_MakeAvailable(SDL3)
endblock()
