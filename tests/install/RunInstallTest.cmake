# Script of the install_consumer test (see CMakeLists.txt). Every step must succeed, and the
# consumer's storybook must list its two stories.
cmake_minimum_required(VERSION 3.25)

foreach(variable IN ITEMS DSB_BUILD_DIR DSB_CONSUMER_DIR DSB_WORK_DIR DSB_GENERATOR
                          DSB_CXX_COMPILER)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "RunInstallTest.cmake: ${variable} is not set")
    endif()
endforeach()
# An empty DSB_CONFIG, from a single-config build without a build type, stays empty: that build
# exports its targets for the empty configuration, which an install for Debug would leave out.
set(config_args)
if(DSB_CONFIG)
    set(config_args --config "${DSB_CONFIG}")
endif()

# The consumer builds with the tools DearStorybook was built with: a build tool off the PATH, a
# toolchain file, a Visual Studio platform or toolset.
set(generator_args -G "${DSB_GENERATOR}")
if(DSB_GENERATOR_PLATFORM)
    list(APPEND generator_args -A "${DSB_GENERATOR_PLATFORM}")
endif()
if(DSB_GENERATOR_TOOLSET)
    list(APPEND generator_args -T "${DSB_GENERATOR_TOOLSET}")
endif()
if(DSB_MAKE_PROGRAM)
    list(APPEND generator_args "-DCMAKE_MAKE_PROGRAM=${DSB_MAKE_PROGRAM}")
endif()
if(DSB_TOOLCHAIN_FILE)
    list(APPEND generator_args "-DCMAKE_TOOLCHAIN_FILE=${DSB_TOOLCHAIN_FILE}")
endif()

set(prefix "${DSB_WORK_DIR}/prefix")
set(consumer_build "${DSB_WORK_DIR}/consumer")
file(REMOVE_RECURSE "${DSB_WORK_DIR}")

function(run description)
    execute_process(COMMAND ${ARGN}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${description} failed (${result}):\n${output}")
    endif()
    set(run_output "${output}" PARENT_SCOPE)
endfunction()

run("Installing DearStorybook"
    "${CMAKE_COMMAND}" --install "${DSB_BUILD_DIR}" --prefix "${prefix}" ${config_args})
run("Configuring the consumer"
    "${CMAKE_COMMAND}" -S "${DSB_CONSUMER_DIR}" -B "${consumer_build}" ${generator_args}
        "-DCMAKE_BUILD_TYPE=${DSB_CONFIG}"
        "-DCMAKE_CXX_COMPILER=${DSB_CXX_COMPILER}"
        "-DCMAKE_PREFIX_PATH=${prefix}"
        -DCMAKE_FIND_PACKAGE_NO_PACKAGE_REGISTRY=ON)
run("Building the consumer"
    "${CMAKE_COMMAND}" --build "${consumer_build}" ${config_args})

find_program(storybook consumer_storybook
    PATHS "${consumer_build}" "${consumer_build}/${DSB_CONFIG}"
    NO_DEFAULT_PATH REQUIRED)
run("Running the consumer's storybook" "${storybook}" list)
foreach(story IN ITEMS example-greeting--default example-greeting--loud)
    if(NOT run_output MATCHES "${story}")
        message(FATAL_ERROR "The consumer's storybook does not list ${story}:\n${run_output}")
    endif()
endforeach()
message(STATUS "The installed DearStorybook builds and runs a consumer:\n${run_output}")
