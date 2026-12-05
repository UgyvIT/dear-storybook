# dsb_mcp_tools: the storybook's MCP tools, resources, prompts and skill on top of dsb_mcp. Each
# tool reads its arguments, calls one WorkbenchService method and shapes the result; the logic
# lives in dsb_services, shared with the CLI and the GUI.
dsb_add_library(dsb_mcp_tools
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/mcp_tools/workbench_tools.h"
    SOURCES
        image_content.cpp
        image_content.h
        instructions.cpp
        prompt_texts.cpp
        prompt_texts.h
        prompts.cpp
        prompts.h
        register_tools.cpp
        render_arguments.cpp
        render_arguments.h
        resources.cpp
        resources.h
        schema_builder.cpp
        schema_builder.h
        schemas.h
        schemas_common.cpp
        schemas_discovery.cpp
        schemas_render.cpp
        schemas_test.cpp
        schemas_write.cpp
        skill.cpp
        skill.h
        skill_texts.cpp
        skill_texts.h
        story_images.cpp
        story_images.h
        test_arguments.h
        test_images.cpp
        test_images.h
        tool_accept_baseline.cpp
        tool_arguments.cpp
        tool_arguments.h
        tool_diff.cpp
        tool_get_logs.cpp
        tool_get_story.cpp
        tool_list.cpp
        tool_open_in_gui.cpp
        tool_reload.cpp
        tool_render.cpp
        tool_render_matrix.cpp
        tool_run_tests.cpp
        tool_save_story.cpp
        tool_result.h
        tools.h
    PUBLIC
        dsb_mcp
        dsb_services)

# The private headers, for white-box tests.
add_library(dsb_mcp_tools_internals INTERFACE)
target_include_directories(dsb_mcp_tools_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_mcp_tools_internals INTERFACE dsb_mcp_tools)
