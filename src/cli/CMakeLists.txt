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
        cmd_gui.cpp
        cmd_list.cpp
        cmd_mcp.cpp
        cmd_schema.cpp
        cmd_screenshot_ui.cpp
        cmd_shot.cpp
        cmd_test.cpp
        common_options.cpp
        common_options.h
        gui_launcher.h
        command_context.h
        command_set.h
        commands.h
        main_entry.cpp
        page_address.h
        storybook_info.cpp
        terminal.cpp
        terminal.h
        test_output.cpp
        test_output.h
        text_table.cpp
        text_table.h
        workbench_request.cpp
        workbench_request.h
    PUBLIC
        dsb_core
        dsb_services
    PRIVATE
        dsb_app_ui
        dsb_mcp_tools
        $<BUILD_INTERFACE:CLI11::CLI11>)

# The `gui` command opens a window only where the SDL3 shell is built; elsewhere it explains
# how to get one.
if(TARGET dsb_app_platform)
    target_sources(dsb_cli PRIVATE gui_launcher_window.cpp)
    target_link_libraries(dsb_cli PRIVATE dsb_app_platform)
else()
    target_sources(dsb_cli PRIVATE gui_launcher_none.cpp)
endif()

# In a web page, links to a story are URLs on the page's address.
if(EMSCRIPTEN)
    target_sources(dsb_cli PRIVATE page_address_web.cpp)
else()
    target_sources(dsb_cli PRIVATE page_address_none.cpp)
endif()

# The private headers, for white-box tests.
add_library(dsb_cli_internals INTERFACE)
target_include_directories(dsb_cli_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_cli_internals INTERFACE dsb_cli)
