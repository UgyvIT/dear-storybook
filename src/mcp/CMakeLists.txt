# dsb_mcp: a small, generic Model Context Protocol layer: newline-delimited JSON-RPC 2.0
# messages and the transports that carry them. It knows nothing about DearStorybook and
# depends on dsb_base only, so other servers can reuse it.
set(inc "${PROJECT_SOURCE_DIR}/include/dsb/mcp")

dsb_add_library(dsb_mcp
    HEADERS
        "${inc}/json_rpc.h"
        "${inc}/transport.h"
    SOURCES
        json_rpc.cpp
        json_rpc_parse.cpp
        line_framing.cpp
        line_framing.h
        memory_transport.cpp
        stdio_transport.cpp
    PUBLIC
        dsb_base)

# The private headers, for white-box tests.
add_library(dsb_mcp_internals INTERFACE)
target_include_directories(dsb_mcp_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_mcp_internals INTERFACE dsb_mcp)
