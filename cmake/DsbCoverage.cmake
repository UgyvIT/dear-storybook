# dsb_target_coverage(<target>) and the `coverage` report target.
#
# Coverage instruments only DearStorybook's own targets. The report is produced by gcovr as HTML
# (build/<preset>/coverage/index.html) and Cobertura XML for CI dashboards.
include_guard(GLOBAL)

function(dsb_target_coverage target)
    if(NOT DSB_ENABLE_COVERAGE)
        return()
    endif()
    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:--coverage;-O0;-fno-inline>")
    # Public: a program that links an instrumented static or object library needs the coverage
    # runtime too, even when it is not instrumented itself (dsb_add_storybook's executable). The
    # build interface only: an installed package never asks its consumers for it.
    target_link_options(${target} PUBLIC
        "$<BUILD_INTERFACE:$<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:--coverage>>")
endfunction()

function(dsb_add_coverage_report_target)
    if(NOT DSB_ENABLE_COVERAGE OR TARGET coverage)
        return()
    endif()

    find_program(DSB_GCOVR_EXECUTABLE gcovr)
    if(NOT DSB_GCOVR_EXECUTABLE)
        message(WARNING "DSB_ENABLE_COVERAGE is ON but gcovr was not found; no `coverage` target")
        return()
    endif()

    set(out_dir "${PROJECT_BINARY_DIR}/coverage")
    add_custom_target(coverage
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${out_dir}"
        COMMAND "${DSB_GCOVR_EXECUTABLE}"
            --root "${PROJECT_SOURCE_DIR}"
            --filter "${PROJECT_SOURCE_DIR}/src/"
            --filter "${PROJECT_SOURCE_DIR}/include/"
            --exclude "${PROJECT_SOURCE_DIR}/src/app_platform/"
            --html-details "${out_dir}/index.html"
            --cobertura "${out_dir}/cobertura.xml"
            --print-summary
            "${PROJECT_BINARY_DIR}"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
        COMMENT "Generating the coverage report in ${out_dir}"
        VERBATIM)
endfunction()
