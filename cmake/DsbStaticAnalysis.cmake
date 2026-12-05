# Static analysis and formatting.
#
# - dsb_target_clang_tidy(<target>): runs clang-tidy while compiling the target when
#   DSB_ENABLE_CLANG_TIDY is ON (called by dsb_target_defaults, so only our own code is analysed).
# - `format`        rewrites every tracked C++ file with clang-format.
# - `format-check`  fails if any tracked C++ file is not formatted.
# - `check-file-length` fails if a source file exceeds the project's length limit.
# - `lint`          runs both checks.
include_guard(GLOBAL)

option(DSB_ENABLE_CLANG_TIDY "Run clang-tidy while compiling DearStorybook targets" OFF)
add_feature_info(ClangTidy DSB_ENABLE_CLANG_TIDY "clang-tidy analysis during compilation")

if(DSB_ENABLE_CLANG_TIDY)
    find_program(DSB_CLANG_TIDY_EXECUTABLE NAMES clang-tidy REQUIRED)
endif()

function(dsb_target_clang_tidy target)
    if(NOT DSB_ENABLE_CLANG_TIDY)
        return()
    endif()
    set(command "${DSB_CLANG_TIDY_EXECUTABLE}" --quiet "--extra-arg=-Wno-unknown-warning-option")
    if(DSB_WARNINGS_AS_ERRORS)
        list(APPEND command "--warnings-as-errors=*")
    endif()
    set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${command}")
endfunction()

function(dsb_add_lint_targets)
    if(TARGET lint)
        return()
    endif()

    find_program(DSB_CLANG_FORMAT_EXECUTABLE NAMES clang-format)
    find_package(Python3 COMPONENTS Interpreter)

    set(lint_dependencies)
    if(DSB_CLANG_FORMAT_EXECUTABLE)
        foreach(mode IN ITEMS fix check)
            set(target_name format)
            if(mode STREQUAL "check")
                set(target_name format-check)
            endif()
            add_custom_target(${target_name}
                COMMAND "${CMAKE_COMMAND}"
                    "-DCLANG_FORMAT=${DSB_CLANG_FORMAT_EXECUTABLE}"
                    "-DMODE=${mode}"
                    "-DROOT=${PROJECT_SOURCE_DIR}"
                    -P "${PROJECT_SOURCE_DIR}/cmake/DsbClangFormatScript.cmake"
                COMMENT "clang-format (${mode})"
                VERBATIM)
        endforeach()
        list(APPEND lint_dependencies format-check)
    endif()

    if(Python3_Interpreter_FOUND)
        add_custom_target(check-file-length
            COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/check_file_length.py"
                --root "${PROJECT_SOURCE_DIR}"
            COMMENT "Checking source file lengths"
            VERBATIM)
        list(APPEND lint_dependencies check-file-length)
    endif()

    add_custom_target(lint DEPENDS ${lint_dependencies})
endfunction()
