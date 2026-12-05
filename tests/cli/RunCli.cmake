# Runs one script test of the demo storybook's command line:
#   cmake -DCASE=<case> -DSTORYBOOK=<executable> -DSNAPSHOT_DIR=<committed baselines>
#         -DGOLDEN_DIR=<expected output> -DWORK_DIR=<scratch directory> -P RunCli.cmake
# The cases are the cli_case_<case> functions in CliCases.cmake. The storybook runs in an empty
# WORK_DIR and writes nothing elsewhere. With DSB_UPDATE_GOLDEN=1 in the environment, goldens
# are rewritten instead of compared.
foreach(var IN ITEMS CASE STORYBOOK SNAPSHOT_DIR GOLDEN_DIR WORK_DIR)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "RunCli: ${var} is not set")
    endif()
endforeach()

include("${CMAKE_CURRENT_LIST_DIR}/CliAssertions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/CliCases.cmake")

if(NOT COMMAND cli_case_${CASE})
    message(FATAL_ERROR "RunCli: there is no case '${CASE}' in CliCases.cmake")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
cmake_language(CALL cli_case_${CASE})
