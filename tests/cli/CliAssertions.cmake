# Helpers of the command line script tests (see RunCli.cmake). Every check fails the test with
# FATAL_ERROR and a message that shows what the storybook printed.

# run_cli(<result> <arguments>...)
# Runs the storybook in WORK_DIR; sets <result>_EXIT, <result>_OUT and <result>_ERR.
function(run_cli result)
    execute_process(
        COMMAND "${STORYBOOK}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}"
        RESULT_VARIABLE exit
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err)
    set(${result}_EXIT "${exit}" PARENT_SCOPE)
    set(${result}_OUT "${out}" PARENT_SCOPE)
    set(${result}_ERR "${err}" PARENT_SCOPE)
endfunction()

# expect_exit(<result> <code>)
function(expect_exit result code)
    if(NOT "${${result}_EXIT}" STREQUAL "${code}")
        message(FATAL_ERROR "Expected exit code ${code}, got ${${result}_EXIT}.\n"
                            "stdout:\n${${result}_OUT}\nstderr:\n${${result}_ERR}")
    endif()
endfunction()

# expect_match(<what> <text> <regex>)
function(expect_match what text regex)
    if(NOT text MATCHES "${regex}")
        message(FATAL_ERROR "Expected ${what} to match '${regex}', got:\n${text}")
    endif()
endfunction()

# expect_golden(<text> <golden file name>)
# Compares with GOLDEN_DIR/<name>; DSB_UPDATE_GOLDEN=1 rewrites the golden instead.
function(expect_golden text name)
    set(golden "${GOLDEN_DIR}/${name}")
    if("$ENV{DSB_UPDATE_GOLDEN}" STREQUAL "1")
        file(WRITE "${golden}" "${text}")
        message(STATUS "Updated ${golden}")
        return()
    endif()
    if(NOT EXISTS "${golden}")
        message(FATAL_ERROR "Missing golden ${golden}; run with DSB_UPDATE_GOLDEN=1 to create it")
    endif()
    file(READ "${golden}" expected)
    if(NOT text STREQUAL expected)
        set(actual "${WORK_DIR}/${name}")
        file(WRITE "${actual}" "${text}")
        message(FATAL_ERROR "Output differs from ${golden}; the actual output is in ${actual}")
    endif()
endfunction()

# expect_file(<path>)
function(expect_file path)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Expected the file ${path}")
    endif()
endfunction()

# expect_same_file(<actual> <expected>)
function(expect_same_file actual expected)
    expect_file("${actual}")
    file(SHA256 "${actual}" actual_hash)
    file(SHA256 "${expected}" expected_hash)
    if(NOT actual_hash STREQUAL expected_hash)
        message(FATAL_ERROR "${actual} differs from ${expected}")
    endif()
endfunction()

# copy_baselines(<directory>)
# Copies the committed baselines, so a case may change them.
function(copy_baselines directory)
    file(MAKE_DIRECTORY "${directory}")
    file(COPY "${SNAPSHOT_DIR}/" DESTINATION "${directory}")
endfunction()
