# dsb_add_library(<name>
#     [HEADERS <public headers>...]   # under include/dsb/, installed with the library
#     [SOURCES <sources>...]
#     [PUBLIC  <targets>...]          # dependencies that appear in the public headers
#     [PRIVATE <targets>...]          # implementation-only dependencies
#     [DETERMINISTIC])                # compile with strict IEEE floating point
#
# Defines one DearStorybook library module as a static library with the alias
# DearStorybook::<name without the dsb_ prefix>, which is also its name when installed. Public headers form a HEADERS file set rooted at
# include/, and the module's own source directory is available for private headers.
include_guard(GLOBAL)

include(DsbTargetDefaults)
include(DsbDeterminism)

function(dsb_add_library name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "DETERMINISTIC" "" "HEADERS;SOURCES;PUBLIC;PRIVATE")
    if(NOT name MATCHES "^dsb_")
        message(FATAL_ERROR "dsb_add_library(${name}): library names must start with dsb_")
    endif()

    add_library(${name} STATIC)
    string(REGEX REPLACE "^dsb_" "" alias "${name}")
    add_library(DearStorybook::${alias} ALIAS ${name})
    set_target_properties(${name} PROPERTIES EXPORT_NAME ${alias})
    set_property(GLOBAL APPEND PROPERTY DSB_LIBRARIES ${name})  # for dsb_install()

    target_sources(${name} PRIVATE ${arg_SOURCES})
    if(arg_HEADERS)
        target_sources(${name} PUBLIC
            FILE_SET HEADERS
            BASE_DIRS "${PROJECT_SOURCE_DIR}/include"
            FILES ${arg_HEADERS})
    endif()

    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${name}
        PUBLIC dsb_config ${arg_PUBLIC}
        PRIVATE ${arg_PRIVATE})

    dsb_target_defaults(${name} FOLDER dsb)
    if(arg_DETERMINISTIC)
        dsb_target_deterministic_fp(${name})
    endif()
endfunction()
