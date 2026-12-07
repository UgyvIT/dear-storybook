dsb_add_test(dsb_mcp_tools_tests
    SOURCES
        discovery_tools_test.cpp
        input_schemas_test.cpp
        open_in_gui_test.cpp
        prompts_test.cpp
        reload_test.cpp
        render_tools_test.cpp
        resources_test.cpp
        schema_builder_test.cpp
        skill_test.cpp
        test_tools_test.cpp
        transcript_test.cpp
        write_tools_test.cpp
        workbench_server.cpp
        workbench_server.h
    LIBRARIES
        dsb_mcp_tools_internals
        dsb_test_mcp_client
        dsb_test_storybook
    LABELS
        unit
        mcp)

# The reload tests run CMake's command mode as the project's build.
target_compile_definitions(dsb_mcp_tools_tests PRIVATE DSB_CMAKE_COMMAND="${CMAKE_COMMAND}")
