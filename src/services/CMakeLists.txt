# dsb_services: the one facade the CLI, MCP and the GUI call. It holds the logic; the front
# ends only parse, print and transport.
dsb_add_library(dsb_services
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/services/project_config.h"
    SOURCES
        config_locator.cpp
        config_locator.h
        config_sections.cpp
        config_sections.h
        project_config.cpp
    PUBLIC
        dsb_base
        dsb_image)

# The private headers, for white-box tests.
add_library(dsb_services_internals INTERFACE)
target_include_directories(dsb_services_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_services_internals INTERFACE dsb_services)
