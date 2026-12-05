# dsb_mcp: a small, generic Model Context Protocol server: newline-delimited JSON-RPC 2.0
# messages, the transports that carry them, and the protocol lifecycle of both protocol eras.
# It knows nothing about DearStorybook and depends on dsb_base only, so other servers can
# reuse it.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/mcp")

dsb_add_library(dsb_mcp
    HEADERS
        "${inc}/json_rpc.h"
        "${inc}/protocol.h"
        "${inc}/server.h"
        "${inc}/transport.h"
    SOURCES
        dispatcher.cpp
        dispatcher.h
        json_rpc.cpp
        json_rpc_parse.cpp
        lifecycle.cpp
        lifecycle.h
        line_framing.cpp
        line_framing.h
        memory_transport.cpp
        method_table.cpp
        method_table.h
        rpc_errors.cpp
        rpc_errors.h
        server.cpp
        stdio_transport.cpp
    PUBLIC
        dsb_base)

# The private headers, for white-box tests.
add_library(dsb_mcp_internals INTERFACE)
target_include_directories(dsb_mcp_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_mcp_internals INTERFACE dsb_mcp)
