# dsb_web_storybook(<name> [CONFIG <file>])
#
# Turns the storybook executable <name> into a web page; dsb_add_storybook calls it when the
# build targets Emscripten. The page is <name>.html with <name>.js and <name>.wasm beside it, in
# ${CMAKE_BINARY_DIR}/web, the directory to serve over HTTP (browsers refuse to load
# WebAssembly from file:// URLs). It:
#
# - links with WebGL 2 (OpenGL ES 3.0, which the GUI's renderer uses), a memory that grows on
#   demand, and the page template web/shell.html beside this module;
# - embeds CONFIG, the project config baked in as the default, in the page's in-memory file
#   system at dsb_web_path(CONFIG), where dsb_add_storybook tells the storybook to look: the
#   page has no use for the build machine's directories, and would publish them;
# - exits the runtime when main returns without having started the workbench (a bad link,
#   no WebGL 2), so that the page can show why.
#
# Every C++ translation unit must be compiled with -fwasm-exceptions (cmake/toolchains/
# emscripten.cmake does so): a failing story is reported by catching an exception.
include_guard(GLOBAL)

set_property(GLOBAL PROPERTY DSB_WEB_SHELL "${CMAKE_CURRENT_LIST_DIR}/web/shell.html")

# dsb_web_path(<out-var> <file>): where a page finds <file> of the build machine, which
# dsb_web_storybook embeds: /storybook/<file name>, in the page's in-memory file system.
function(dsb_web_path out file)
    cmake_path(GET file FILENAME name)
    set(${out} "/storybook/${name}" PARENT_SCOPE)
endfunction()

function(dsb_web_storybook name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "CONFIG" "")
    # Wherever the flag is given: in the flags of every build or of this configuration, or with
    # add_compile_options or target_compile_options.
    string(TOUPPER "${CMAKE_BUILD_TYPE}" config)
    get_property(directory_options DIRECTORY PROPERTY COMPILE_OPTIONS)
    get_target_property(target_options ${name} COMPILE_OPTIONS)
    set(given "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${config}} ${directory_options}")
    if(target_options)
        string(APPEND given " ${target_options}")
    endif()
    if(NOT given MATCHES "-f(wasm-)?exceptions")
        message(WARNING
            "dsb_web_storybook(${name}): neither CMAKE_CXX_FLAGS nor the compile options have "
            "-fwasm-exceptions or -fexceptions, so Emscripten aborts the page where "
            "DearStorybook would report a failing story. Use cmake/toolchains/emscripten.cmake "
            "or add -fwasm-exceptions to the compile and link flags.")
    endif()

    get_property(shell GLOBAL PROPERTY DSB_WEB_SHELL)
    set_target_properties(${name} PROPERTIES
        SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/web")
    target_link_options(${name} PRIVATE
        -sMIN_WEBGL_VERSION=2
        -sMAX_WEBGL_VERSION=2
        -sGL_ENABLE_GET_PROC_ADDRESS
        -sALLOW_MEMORY_GROWTH
        # Phones end a tab long before the WebAssembly limit of 4 GB: a cap the storybook stays
        # far below, so that growing never asks for more than a phone gives.
        -sMAXIMUM_MEMORY=1gb
        -sWASM_LEGACY_EXCEPTIONS=1  # the encoding the page checks for (toolchains/emscripten)
        # Module.dsbState() in the page reads the workbench's state through it.
        -sEXPORTED_RUNTIME_METHODS=UTF8ToString
        -sSTACK_SIZE=1MB
        -sENVIRONMENT=web
        -sEXIT_RUNTIME
        "SHELL:--shell-file \"${shell}\"")
    set_property(TARGET ${name} APPEND PROPERTY LINK_DEPENDS "${shell}")

    if(arg_CONFIG)
        # --embed-file reads <source>@<destination>; a literal @ in a path is written @@.
        dsb_web_path(destination "${arg_CONFIG}")
        string(REPLACE "@" "@@" source "${arg_CONFIG}")
        string(REPLACE "@" "@@" destination "${destination}")
        target_link_options(${name} PRIVATE
            "SHELL:--embed-file \"${source}@${destination}\"")
        set_property(TARGET ${name} APPEND PROPERTY LINK_DEPENDS "${arg_CONFIG}")
    endif()
endfunction()
