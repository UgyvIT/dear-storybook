# dsb_add_test(<name> SOURCES <files>... [LIBRARIES <targets>...] [LABELS <labels>...])
#
# Creates a GoogleTest executable linked with the shared test support library (which provides
# main()), applies the project build policies, and registers every test case with CTest at test
# time (PRE_TEST discovery keeps the build free of test execution). LABELS become CTest labels,
# e.g. `unit`, `integration`, `snapshot`, `cli`, `mcp`, `ui`.
include_guard(GLOBAL)

include(GoogleTest)

function(dsb_add_test name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;LIBRARIES;LABELS")
    if(NOT arg_SOURCES)
        message(FATAL_ERROR "dsb_add_test(${name}): SOURCES is required")
    endif()
    if(NOT arg_LABELS)
        set(arg_LABELS unit)
    endif()

    add_executable(${name} ${arg_SOURCES})
    target_link_libraries(${name} PRIVATE dsb_test_support ${arg_LIBRARIES})
    dsb_target_defaults(${name} FOLDER tests)

    gtest_discover_tests(${name}
        DISCOVERY_MODE PRE_TEST
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        PROPERTIES LABELS "${arg_LABELS}")
endfunction()
