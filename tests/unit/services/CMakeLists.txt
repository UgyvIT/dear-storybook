dsb_add_test(dsb_services_tests
    SOURCES
        build_runner_test.cpp
        config_parse_test.cpp
        config_test_files.h
        confinement_test.cpp
        conventions_test.cpp
        diagnostic_parser_test.cpp
        docs_markdown_test.cpp
        dto_json_test.cpp
        log_store_test.cpp
        markdown_test.cpp
        matrix_service_test.cpp
        project_config_test.cpp
        story_facts_test.cpp
        story_file_append_test.cpp
        story_file_test.cpp
        story_name_test.cpp
        workbench_baseline_test.cpp
        workbench_diff_test.cpp
        workbench_discovery_test.cpp
        workbench_matrix_test.cpp
        workbench_no_args_test.cpp
        workbench_render_test.cpp
        workbench_save_story_apply_test.cpp
        workbench_save_story_test.cpp
        workbench_session_test.cpp
        workbench_tests_test.cpp
    LIBRARIES
        dsb_services_internals
        dsb_test_storybook)

# The build runner tests run CMake's command mode as their build.
target_compile_definitions(dsb_services_tests PRIVATE DSB_CMAKE_COMMAND="${CMAKE_COMMAND}")
