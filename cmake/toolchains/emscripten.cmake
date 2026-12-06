# Toolchain for the web build (preset `emscripten`): Emscripten's own toolchain file, found
# through the emsdk environment, plus the flags every translation unit of the build must share.
#
# tools/build-web.sh runs the preset inside the official emscripten/emsdk Docker image, where
# EMSDK is set. Elsewhere, activate an emsdk first (`source <emsdk>/emsdk_env.sh`), or put an
# Emscripten whose `emcc` is on the PATH (a distribution package, Homebrew).

# Emscripten's CMake modules: <emscripten>/cmake/Modules/Platform/Emscripten.cmake.
set(_dsb_emscripten_toolchain "")
if(DEFINED ENV{EMSDK})
    set(_dsb_emscripten_toolchain
        "$ENV{EMSDK}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
elseif(DEFINED ENV{EMSCRIPTEN})
    set(_dsb_emscripten_toolchain "$ENV{EMSCRIPTEN}/cmake/Modules/Platform/Emscripten.cmake")
else()
    find_program(_dsb_emcc NAMES emcc NO_CACHE)
    if(_dsb_emcc)
        # emcc may be a symbolic link into the Emscripten directory (Homebrew).
        file(REAL_PATH "${_dsb_emcc}" _dsb_emcc)
        cmake_path(GET _dsb_emcc PARENT_PATH _dsb_emscripten_root)
        set(_dsb_emscripten_toolchain
            "${_dsb_emscripten_root}/cmake/Modules/Platform/Emscripten.cmake")
    endif()
endif()

if(NOT _dsb_emscripten_toolchain OR NOT EXISTS "${_dsb_emscripten_toolchain}")
    message(FATAL_ERROR
        "The 'emscripten' preset needs Emscripten, which was not found (looked for the EMSDK "
        "and EMSCRIPTEN environment variables and for emcc on the PATH). Build with "
        "tools/build-web.sh, which needs nothing but Docker, or activate an emsdk first: "
        "source <emsdk>/emsdk_env.sh")
endif()

include("${_dsb_emscripten_toolchain}")

# DearStorybook reports a failing story by catching the exception its ImGui assertion throws,
# and Emscripten does not catch C++ exceptions unless asked to. WebAssembly's native exception
# handling is the fast way; it must be on for every C++ translation unit and for the link.
set(CMAKE_CXX_FLAGS_INIT "-fwasm-exceptions")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fwasm-exceptions")
