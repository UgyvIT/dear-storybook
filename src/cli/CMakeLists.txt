# dsb_cli: the dearstorybook command line. It parses, calls one service method and prints;
# the logic lives in dsb_services.
dsb_add_library(dsb_cli
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/cli/cli.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/cli/storybook_info.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/main.h"
    SOURCES
        broken_pipe.cpp
        broken_pipe.h
        cli.cpp
        cli_output.cpp
        cli_output.h
        cli_parser.cpp
        cli_parser.h
        cmd_docs.cpp
        cmd_list.cpp
        cmd_mcp.cpp
        cmd_schema.cpp
        cmd_shot.cpp
        cmd_test.cpp
        common_options.cpp
        common_options.h
        command_context.h
        command_set.h
        commands.h
        main_entry.cpp
        storybook_info.cpp
        terminal.cpp
        terminal.h
        test_output.cpp
        test_output.h
        text_table.cpp
        text_table.h
    PUBLIC
        dsb_core
        dsb_services
    PRIVATE
        dsb_mcp_tools
        $<BUILD_INTERFACE:CLI11::CLI11>)

# The private headers, for white-box tests.
add_library(dsb_cli_internals INTERFACE)
target_include_directories(dsb_cli_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_cli_internals INTERFACE dsb_cli)
