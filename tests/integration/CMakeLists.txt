# Integration tests over the real demo storybook: its registry and props as the services see
# them, and the MCP server end to end, in process, against the committed baselines.
dsb_add_test(demo_integration_tests
    SOURCES
        demo_capture_damage_test.cpp
        demo_mcp_test.cpp
        demo_registry_test.cpp
        demo_session_test.cpp
    LIBRARIES
        demo_storybook_stories
        dsb_mcp_tools
        dsb_services
        dsb_test_mcp_client
    LABELS
        integration
        mcp)
target_compile_definitions(demo_integration_tests PRIVATE
    DEMO_CONFIG_FILE="${PROJECT_SOURCE_DIR}/dearstorybook.json")
