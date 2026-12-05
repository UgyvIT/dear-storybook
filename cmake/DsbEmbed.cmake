# dsb_embed_binary(<target> FILE <path> FUNCTION <name> [NAMESPACE <namespace>])
#
# Compiles the bytes of a file into <target>. At build time DsbEmbedScript.cmake generates
#
#     dsb_embed/<name>.h     std::span<const unsigned char> <name>() noexcept;
#     <name>.cpp             the bytes as a constexpr array in static storage
#
# in <namespace> (default dsb::embedded). Sources of <target> include the header as
# "dsb_embed/<name>.h". The step reruns when the file or the script changes. The generated source
# is excluded from clang-tidy: it is data, not code.
#
# Portable alternative to C23 #embed, which the supported compilers do not all provide.
include_guard(GLOBAL)

function(dsb_embed_binary target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "FILE;FUNCTION;NAMESPACE" "")
    foreach(required IN ITEMS FILE FUNCTION)
        if(NOT arg_${required})
            message(FATAL_ERROR "dsb_embed_binary(${target}): ${required} is required")
        endif()
    endforeach()
    if(NOT arg_FUNCTION MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
        message(FATAL_ERROR "dsb_embed_binary(${target}): FUNCTION must be a C++ identifier")
    endif()
    if(NOT arg_NAMESPACE)
        set(arg_NAMESPACE dsb::embedded)
    endif()

    cmake_path(ABSOLUTE_PATH arg_FILE BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE)
    if(NOT EXISTS "${arg_FILE}")
        message(FATAL_ERROR "dsb_embed_binary(${target}): ${arg_FILE} does not exist")
    endif()

    set(script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DsbEmbedScript.cmake")
    set(root "${CMAKE_CURRENT_BINARY_DIR}/dsb_embed/${target}")
    set(include "dsb_embed/${arg_FUNCTION}.h")
    set(header "${root}/${include}")
    set(source "${root}/${arg_FUNCTION}.cpp")
    cmake_path(GET arg_FILE FILENAME file_name)

    add_custom_command(
        OUTPUT "${header}" "${source}"
        COMMAND "${CMAKE_COMMAND}"
            "-DINPUT=${arg_FILE}"
            "-DSOURCE=${source}"
            "-DHEADER=${header}"
            "-DINCLUDE=${include}"
            "-DNAMESPACE=${arg_NAMESPACE}"
            "-DFUNCTION=${arg_FUNCTION}"
            -P "${script}"
        DEPENDS "${arg_FILE}" "${script}"
        COMMENT "Embedding ${file_name}"
        VERBATIM)

    target_sources(${target} PRIVATE "${source}" "${header}")
    target_include_directories(${target} PRIVATE "${root}")
    set_source_files_properties("${source}" PROPERTIES SKIP_LINTING ON)
endfunction()
