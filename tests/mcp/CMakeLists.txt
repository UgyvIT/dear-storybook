# Drives the real storybook's mcp command over stdio, as an MCP client does: the binary, its
# stdin and stdout, and that stdout carries protocol lines only.
find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
    message(STATUS "Python 3 not found: the MCP stdio test is not registered")
    return()
endif()

add_test(NAME Mcp.stdio
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/mcp_stdio_test.py"
        "$<TARGET_FILE:demo_storybook>")
set_tests_properties(Mcp.stdio PROPERTIES LABELS mcp TIMEOUT 120)
