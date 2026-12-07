# dsb_mcp: a small, generic Model Context Protocol server: newline-delimited JSON-RPC 2.0
# messages, the transports that carry them, the lifecycle of both protocol eras, and the tool,
# resource and prompt methods over what callers register. It knows nothing about
# DearStorybook and depends on dsb_base only, so other servers can reuse it; dsb_mcp_tools
# registers the storybook's tools.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/mcp")

dsb_add_library(dsb_mcp
    HEADERS
        "${inc}/content.h"
        "${inc}/json_rpc.h"
        "${inc}/line_peek.h"
        "${inc}/prompt.h"
        "${inc}/protocol.h"
        "${inc}/resource.h"
        "${inc}/server.h"
        "${inc}/skill.h"
        "${inc}/supervisor.h"
        "${inc}/tool.h"
        "${inc}/transport.h"
    SOURCES
        client_writer.cpp
        client_writer.h
        content.cpp
        dispatcher.cpp
        dispatcher.h
        json_rpc.cpp
        json_rpc_parse.cpp
        lifecycle.cpp
        lifecycle.h
        line_framing.cpp
        line_framing.h
        line_peek.cpp
        memory_transport.cpp
        method_table.cpp
        method_table.h
        params.cpp
        params.h
        pending_requests.cpp
        pending_requests.h
        prompt.cpp
        prompts_handler.cpp
        prompts_handler.h
        protocol_stdout.cpp
        protocol_stdout.h
        resource.cpp
        resources_handler.cpp
        resources_handler.h
        rpc_errors.cpp
        rpc_errors.h
        skill.cpp
        skill_registry.cpp
        skill_registry.h
        server.cpp
        stdio_transport.cpp
        supervisor.cpp
        supervisor_replies.cpp
        supervisor_replies.h
        tool.cpp
        tools_handler.cpp
        tools_handler.h
        wire_json.cpp
        wire_json.h
        worker_link.cpp
        worker_link.h
    PUBLIC
        dsb_base)

# The private headers, for white-box tests.
add_library(dsb_mcp_internals INTERFACE)
target_include_directories(dsb_mcp_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_mcp_internals INTERFACE dsb_mcp)
