# dsb_add_storybook(<name>
#     STORIES <files>...         # the *.stories.cpp files
#     [ADAPTER <files>...]       # the host adapter: the file with DSB_REGISTER_HOST_ADAPTER and
#                                # its helpers; without one, stories use the default adapter
#     [LINK <targets>...]        # the component libraries the stories draw
#     [CONFIG <file>]            # dearstorybook.json, baked in as the default config
#     [SNAPSHOT_DIR <dir>]       # baselines when the config names none;
#                                # default ${CMAKE_CURRENT_SOURCE_DIR}/__snapshots__
#     [NO_TESTS])                # register no CTest tests
#
# Builds a storybook executable: the DearStorybook command line (and GUI, when built) over the
# given stories. Relative paths are relative to the current source directory. It creates:
#
# - <name>_stories: an OBJECT library of the stories and the adapter, linking
#   DearStorybook::dsb and LINK, compiled with strict floating point so that snapshots match on
#   every machine. An object library, because the stories register themselves from static
#   objects, which the linker would drop from a static library.
# - <name>: the executable, linking DearStorybook::workbench, with the storybook's name, config
#   and snapshot directory baked into a generated source.
# - the CTest tests <name>.smoke (`test --kinds smoke`) and <name>.snapshots
#   (`test --kinds snapshot`, which also writes an HTML report), labelled `snapshot`; their
#   output goes into the build tree.
# - <name>_update_baselines: a target that runs `<name> test --update-baselines`.
#
# Built with Emscripten, <name> is a web page instead (see DsbWeb.cmake), and neither the tests
# nor the update target exist: a page cannot write baselines.
#
# Our own build policies (warnings, clang-tidy) are not applied, because consumers have theirs;
# call them on <name>_stories as needed.
include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/DsbDeterminism.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/DsbWeb.cmake")

set_property(GLOBAL PROPERTY DSB_STORYBOOK_MODULE_DIR "${CMAKE_CURRENT_LIST_DIR}")

function(dsb_add_storybook name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "NO_TESTS" "CONFIG;SNAPSHOT_DIR" "STORIES;ADAPTER;LINK")
    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "dsb_add_storybook(${name}): unknown arguments: ${arg_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT arg_STORIES)
        message(FATAL_ERROR "dsb_add_storybook(${name}): STORIES is required")
    endif()

    set(config "")
    if(arg_CONFIG)
        cmake_path(ABSOLUTE_PATH arg_CONFIG BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                   NORMALIZE OUTPUT_VARIABLE config)
    endif()
    set(snapshot_dir "${CMAKE_CURRENT_SOURCE_DIR}/__snapshots__")
    if(arg_SNAPSHOT_DIR)
        cmake_path(ABSOLUTE_PATH arg_SNAPSHOT_DIR BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                   NORMALIZE OUTPUT_VARIABLE snapshot_dir)
    endif()

    add_library(${name}_stories OBJECT ${arg_STORIES} ${arg_ADAPTER})
    target_link_libraries(${name}_stories PUBLIC DearStorybook::dsb ${arg_LINK})
    dsb_target_deterministic_fp(${name}_stories)

    # Baked in as the storybook sees them. A page has only its in-memory file system, where
    # dsb_web_storybook embeds the config, and the build machine's paths would be published.
    set(DSB_STORYBOOK_CONFIG "${config}")
    set(DSB_STORYBOOK_SNAPSHOT_DIR "${snapshot_dir}")
    if(EMSCRIPTEN)
        if(config)
            dsb_web_path(DSB_STORYBOOK_CONFIG "${config}")
        endif()
        dsb_web_path(DSB_STORYBOOK_SNAPSHOT_DIR "${snapshot_dir}")
    endif()

    get_property(module_dir GLOBAL PROPERTY DSB_STORYBOOK_MODULE_DIR)
    set(info_source "${CMAKE_CURRENT_BINARY_DIR}/${name}_storybook_info.cpp")
    set(DSB_STORYBOOK_NAME "${name}")
    configure_file("${module_dir}/DsbStorybookInfo.cpp.in" "${info_source}" @ONLY)

    add_executable(${name} "${info_source}")
    target_link_libraries(${name} PRIVATE ${name}_stories DearStorybook::workbench)
    set_target_properties(${name} ${name}_stories PROPERTIES FOLDER "${name}")

    if(EMSCRIPTEN)
        dsb_web_storybook(${name} CONFIG "${config}")
        return()
    endif()

    if(NOT arg_NO_TESTS)
        set(out "${CMAKE_CURRENT_BINARY_DIR}/${name}-tests")
        add_test(NAME ${name}.smoke
            COMMAND ${name} test --kinds smoke --out "${out}/smoke")
        add_test(NAME ${name}.snapshots
            COMMAND ${name} test --kinds snapshot --out "${out}/snapshots"
                    --html "${out}/report")
        set_tests_properties(${name}.smoke ${name}.snapshots PROPERTIES LABELS snapshot)
    endif()

    add_custom_target(${name}_update_baselines
        COMMAND ${name} test --update-baselines --out "${CMAKE_CURRENT_BINARY_DIR}/${name}-update"
        COMMENT "Updating the baselines of ${name} in ${snapshot_dir}"
        USES_TERMINAL
        VERBATIM)
    set_target_properties(${name}_update_baselines PROPERTIES FOLDER "${name}")
endfunction()
