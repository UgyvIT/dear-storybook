dsb_add_test(dsb_mcp_tests
    SOURCES
        client_writer_test.cpp
        dispatcher_test.cpp
        json_rpc_envelope_test.cpp
        json_rpc_test.cpp
        line_peek_test.cpp
        memory_transport_test.cpp
        pending_requests_test.cpp
        prompts_handler_test.cpp
        read_all.h
        resources_handler_test.cpp
        server_lifecycle_test.cpp
        server_messages_test.cpp
        server_skills_test.cpp
        stdio_transport_test.cpp
        supervisor_refusal_test.cpp
        supervisor_replies_test.cpp
        supervisor_test.cpp
        supervisor_test_client.h
        tool_registry_test.cpp
        tools_handler_test.cpp
        uri_template_test.cpp
    LIBRARIES
        dsb_mcp_internals
        dsb_test_mcp_client
    LABELS
        unit
        mcp)

# The supervisor tests run a stand-in worker.
add_executable(dsb_mcp_fake_worker fake_worker.cpp)
target_link_libraries(dsb_mcp_fake_worker PRIVATE nlohmann_json::nlohmann_json)
dsb_target_defaults(dsb_mcp_fake_worker FOLDER tests)
add_dependencies(dsb_mcp_tests dsb_mcp_fake_worker)
target_compile_definitions(dsb_mcp_tests PRIVATE
    DSB_MCP_FAKE_WORKER="$<TARGET_FILE:dsb_mcp_fake_worker>")
