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
# handling is the fast way; it must be on for every C++ translation unit and for the link. Its
# legacy encoding is named explicitly, so that a newer Emscripten with another default cannot
# switch it silently: Safari 15.2 and Chrome 95 run the legacy encoding, while the standardized
# one (exnref) needs browsers from 2025 on. The page checks for it before it loads.
#
# A page is meant to be published, and the build machine's directories mean nothing in it: the
# file names the compiler writes into the code (__FILE__ in assertions, the std::source_location
# of each story) are made relative to the build and source trees. Quoted: the flags are split on
# spaces, which a checkout's path may hold.
set(_dsb_relative_file_names
    "\"-ffile-prefix-map=${CMAKE_BINARY_DIR}/=\" \"-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=\"")
set(CMAKE_C_FLAGS_INIT "${_dsb_relative_file_names}")
set(_dsb_wasm_exceptions "-fwasm-exceptions -sWASM_LEGACY_EXCEPTIONS=1")
set(CMAKE_CXX_FLAGS_INIT "${_dsb_wasm_exceptions} ${_dsb_relative_file_names}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_dsb_wasm_exceptions}")
