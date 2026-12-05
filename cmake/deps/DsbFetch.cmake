# dsb_declare_dependency(<name> URL <url> SHA256 <hash> [INSTALLED] [SOURCE_SUBDIR <dir>]
#                        [FIND_PACKAGE_ARGS <args>...])
#
# Declares a pinned third-party dependency for FetchContent:
# - the archive is identified by URL and verified by SHA-256 (supply-chain integrity);
# - downloaded archives are cached in DSB_DOWNLOAD_CACHE, shared by every build tree, so that
#   switching presets never downloads twice; each build tree still extracts its own copy;
# - headers are consumed as SYSTEM includes, so third-party warnings never reach our builds;
# - with DSB_USE_SYSTEM_DEPS=ON, find_package(<FIND_PACKAGE_ARGS>) is tried first;
# - its targets stay out of the ALL target, unless it is INSTALLED and DSB_INSTALL is on: the
#   installed package links it, so its own install rules must run, and CMake skips the install
#   rules of an EXCLUDE_FROM_ALL directory;
# - SOURCE_SUBDIR names the directory whose CMakeLists.txt FetchContent_MakeAvailable adds. A
#   directory without one makes it only unpack the sources: for dependencies whose own CMake
#   project builds more than we need, so that we compile the few sources we use ourselves.
#
# The caller makes the dependency available with FetchContent_MakeAvailable(<name>), usually
# inside a block() that sets the dependency's own options.
include_guard(GLOBAL)

include(FetchContent)

set(DSB_DOWNLOAD_CACHE "${PROJECT_SOURCE_DIR}/.deps" CACHE PATH
    "Directory where dependency archives are cached between build trees")

function(dsb_declare_dependency name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "INSTALLED" "URL;SHA256;SOURCE_SUBDIR" "FIND_PACKAGE_ARGS")
    if(NOT arg_URL OR NOT arg_SHA256)
        message(FATAL_ERROR "dsb_declare_dependency(${name}): URL and SHA256 are required")
    endif()

    set(extra_args)
    if(arg_SOURCE_SUBDIR)
        list(APPEND extra_args SOURCE_SUBDIR "${arg_SOURCE_SUBDIR}")
    endif()
    if(DSB_USE_SYSTEM_DEPS AND DEFINED arg_FIND_PACKAGE_ARGS)
        list(APPEND extra_args FIND_PACKAGE_ARGS ${arg_FIND_PACKAGE_ARGS})
    endif()
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28 AND NOT (arg_INSTALLED AND DSB_INSTALL))
        list(APPEND extra_args EXCLUDE_FROM_ALL)
    endif()

    FetchContent_Declare(${name}
        URL "${arg_URL}"
        URL_HASH "SHA256=${arg_SHA256}"
        DOWNLOAD_DIR "${DSB_DOWNLOAD_CACHE}/${name}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SYSTEM
        ${extra_args})
endfunction()
