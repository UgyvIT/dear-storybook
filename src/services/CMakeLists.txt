# dsb_services: the one facade the CLI, MCP and the GUI call. It holds the logic; the front
# ends only parse, print and transport.
dsb_add_library(dsb_services
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/services/conventions.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/docs_markdown.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto_baseline.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto_discovery.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto_json.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto_render.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/dto_test.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/log_store.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/project_config.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/services/workbench_service.h"
    SOURCES
        baseline_service.cpp
        baseline_service.h
        config_locator.cpp
        config_locator.h
        config_sections.cpp
        config_sections.h
        confinement.cpp
        confinement.h
        conventions.cpp
        conventions_text.h
        diff_service.cpp
        diff_service.h
        docs_markdown.cpp
        dto_json_core.cpp
        dto_json_discovery.cpp
        dto_json_render.cpp
        dto_json_snapshot.cpp
        list_service.cpp
        list_service.h
        log_store.cpp
        lookup.cpp
        lookup.h
        markdown.cpp
        markdown.h
        matrix_service.cpp
        matrix_service.h
        project_config.cpp
        project_context.h
        render_service.cpp
        render_service.h
        render_setup.cpp
        render_setup.h
        snapshot_render.cpp
        snapshot_render.h
        story_args.cpp
        story_args.h
        story_facts.cpp
        story_facts.h
        story_file.cpp
        story_file.h
        story_info_service.cpp
        story_info_service.h
        strict_object.cpp
        strict_object.h
        test_service.cpp
        test_service.h
        workbench_service.cpp
    PUBLIC
        dsb_base
        dsb_core
        dsb_describe
        dsb_harness
        dsb_image
        dsb_snapshot)

# The private headers, for white-box tests.
add_library(dsb_services_internals INTERFACE)
target_include_directories(dsb_services_internals INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dsb_services_internals INTERFACE dsb_services)
