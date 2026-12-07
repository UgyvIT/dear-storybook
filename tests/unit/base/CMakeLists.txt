dsb_add_test(dsb_base_tests
    SOURCES
        base64_test.cpp
        current_executable_test.cpp
        error_test.cpp
        expected_test.cpp
        file_io_test.cpp
        glob_test.cpp
        json_object_reader_test.cpp
        json_test.cpp
        log_test.cpp
        process_test.cpp
        random_test.cpp
        sha256_test.cpp
        slug_test.cpp
        strings_test.cpp
        suggest_test.cpp
        type_name_test.cpp
        utf8_test.cpp
        version_test.cpp
    LIBRARIES
        dsb_base)

# The program the process tests start: echo, exit codes, stderr, large output, sleeping.
add_executable(dsb_process_test_child process_test_child.cpp)
dsb_target_defaults(dsb_process_test_child FOLDER tests)
add_dependencies(dsb_base_tests dsb_process_test_child)
target_compile_definitions(dsb_base_tests PRIVATE
    DSB_PROCESS_TEST_CHILD="$<TARGET_FILE:dsb_process_test_child>")
