# dsb_mcp_tools: the storybook's MCP tools, resources and prompts on top of dsb_mcp. Each tool
# reads its arguments, calls one WorkbenchService method and shapes the result; the logic lives
# in dsb_services, shared with the CLI and the GUI.
dsb_add_library(dsb_mcp_tools
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/mcp_tools/workbench_tools.h"
    SOURCES
        register_tools.cpp
        schema_builder.cpp
        schema_builder.h
        schemas.h
        schemas_common.cpp
        schemas_discovery.cpp
        tool_arguments.cpp
        tool_arguments.h
        tool_get_story.cpp
        tool_list.cpp
        tool_result.h
        tools.h
    PUBLIC
        dsb_mcp
        dsb_services)

# The private headers, for white-box tests.
add_library(dsb_mcp_tools_internals INTERFACE)
target_include_directories(dsb_mcp_tools_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_mcp_tools_internals INTERFACE dsb_mcp_tools)
