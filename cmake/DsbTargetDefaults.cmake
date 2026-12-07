# dsb_target_defaults(<target> [FOLDER <ide-folder>])
#
# The single entry point that applies every DearStorybook build policy to one of our own targets:
# language level, warnings, coverage instrumentation, clang-tidy and IDE folder. Libraries, tests and tools all
# go through it so that policies change in exactly one place.
include_guard(GLOBAL)

include(DsbCompilerWarnings)
include(DsbCoverage)
include(DsbStaticAnalysis)

function(dsb_target_defaults target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "FOLDER" "")

    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    # The sources are UTF-8 and so is every text the program writes (reports, JSON, the
    # interface): MSVC would read them, and encode a literal such as "\u00B5s", in the
    # system code page instead.
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/utf-8>")
    if(arg_FOLDER)
        set_target_properties(${target} PROPERTIES FOLDER "${arg_FOLDER}")
    endif()

    dsb_target_warnings(${target})
    dsb_target_coverage(${target})
    dsb_target_clang_tidy(${target})
endfunction()
