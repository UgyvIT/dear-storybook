# The command line script tests, one function per case (see RunCli.cmake). They use the demo
# storybook's committed baselines and its Display/Status badge stories.

set(badge "display-status-badge--default")

function(cli_case_PrintsTheVersion)
    run_cli(run --version)
    expect_exit(run 0)
    expect_match("stdout" "${run_OUT}" "^demo_storybook [0-9]+\\.[0-9]+\\.[0-9]+\n$")
endfunction()

function(cli_case_ListsTheStories)
    run_cli(run list)
    expect_exit(run 0)
    expect_golden("${run_OUT}" list.txt)
endfunction()

function(cli_case_ListsTheStoriesAsJson)
    run_cli(run list --json)
    expect_exit(run 0)
    expect_golden("${run_OUT}" list.json)
endfunction()

function(cli_case_PrintsTheSchema)
    run_cli(run schema display-status-badge)
    expect_exit(run 0)
    expect_golden("${run_OUT}" schema_display_status_badge.json)
endfunction()

# `shot` and `test` draw the same pixels, so a shot in the default mode is the baseline.
function(cli_case_ShotMatchesTheBaseline)
    run_cli(run shot ${badge} -o shot.png)
    expect_exit(run 0)
    expect_same_file("${WORK_DIR}/shot.png" "${SNAPSHOT_DIR}/${badge}/dark-normal-100.png")
endfunction()

function(cli_case_RejectsAnUnknownStory)
    run_cli(run shot actions-button--defualt -o shot.png)
    expect_exit(run 3)
    expect_match("stderr" "${run_ERR}"
                 "Unknown story 'actions-button--defualt'; did you mean 'actions-button--default'")
    if(EXISTS "${WORK_DIR}/shot.png")
        message(FATAL_ERROR "A failed shot must not write an image")
    endif()
endfunction()

function(cli_case_RejectsAnUnknownOption)
    run_cli(run list --no-such-option)
    expect_exit(run 2)
    expect_match("stderr" "${run_ERR}" "--no-such-option")
endfunction()

function(cli_case_TestPassesOnACopyOfTheBaselines)
    copy_baselines("${WORK_DIR}/snapshots")
    run_cli(run test --filter "display-status-badge--*"
            --snapshots snapshots --out out)
    expect_exit(run 0)
    expect_match("stdout" "${run_OUT}" "PASSED: [1-9][0-9]* cases, [1-9][0-9]* passed in")
endfunction()

# A baseline replaced by another mode's image of the same size: the case fails with an actual
# and a diff image, and the reports are written.
function(cli_case_TestFailsOnAChangedBaseline)
    copy_baselines("${WORK_DIR}/snapshots")
    file(COPY_FILE "${SNAPSHOT_DIR}/${badge}/light-normal-100.png"
         "${WORK_DIR}/snapshots/${badge}/dark-normal-100.png")
    run_cli(run test --filter ${badge} --kinds snapshot --snapshots snapshots --out out
            --junit report.xml --html report)
    expect_exit(run 1)
    expect_match("stdout" "${run_OUT}" "FAIL +snapshot +${badge} +dark,normal,100")
    foreach(role IN ITEMS actual diff)
        if(NOT run_OUT MATCHES "${role}: ([^\n]+)")
            message(FATAL_ERROR "The failed case names no ${role} image:\n${run_OUT}")
        endif()
        expect_file("${CMAKE_MATCH_1}")
    endforeach()
    expect_file("${WORK_DIR}/report.xml")
    expect_file("${WORK_DIR}/report/index.html")
    file(READ "${WORK_DIR}/report.xml" junit)
    expect_match("the JUnit report" "${junit}" "<failure")
endfunction()

# Into an empty directory, --update-baselines writes the baselines of every default mode: the
# modes the committed baselines exist in.
function(cli_case_UpdateWritesMissingBaselines)
    run_cli(run test --filter ${badge} --update-baselines --snapshots fresh --out out)
    expect_exit(run 0)
    expect_match("stdout" "${run_OUT}" "UPDATED +snapshot +${badge}")
    file(GLOB expected RELATIVE "${SNAPSHOT_DIR}/${badge}" "${SNAPSHOT_DIR}/${badge}/*.png")
    file(GLOB written RELATIVE "${WORK_DIR}/fresh/${badge}" "${WORK_DIR}/fresh/${badge}/*.png")
    list(SORT expected)
    list(SORT written)
    if(NOT expected OR NOT written STREQUAL expected)
        message(FATAL_ERROR "Expected the baselines ${expected}, got ${written}")
    endif()
endfunction()

function(cli_case_GuiRejectsAnUnknownStory)
    run_cli(run gui --story actions-button--defualt --quit-after-frames 1)
    expect_exit(run 3)
    expect_match("stderr" "${run_ERR}"
                 "Unknown story 'actions-button--defualt'; did you mean 'actions-button--default'")
endfunction()

# The window opens on SDL's offscreen driver (set for every Cli test, so no window ever reaches
# the desktop), draws a few frames of the workbench and closes by itself. A build without the
# GUI, or a machine without an offscreen OpenGL context, says why and the case is skipped. Any
# other failure fails it, whatever warnings stderr holds besides.
function(cli_case_GuiOpensAndCloses)
    run_cli(run gui --story ${badge} --quit-after-frames 3)
    if("${run_EXIT}" STREQUAL "0")
        return()
    endif()
    if("${run_EXIT}" STREQUAL "5")
        expect_match("stderr" "${run_ERR}" "error: This storybook was built without the GUI")
    else()
        # What the platform layer reports when the machine gives it no window or OpenGL context.
        set(no_window "start SDL video" "create an OpenGL window"
                      "(request|create) a [^\n]* context" "make the OpenGL context current")
        list(JOIN no_window "|" reasons)
        expect_exit(run 3)
        expect_match("stderr" "${run_ERR}" "error: Could not (${reasons})")
    endif()
    message("SKIP: ${run_ERR}")
endfunction()
