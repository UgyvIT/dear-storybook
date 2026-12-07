# install_consumer: installs DearStorybook into a fresh prefix, builds examples/consumer against
# it, and runs the consumer's storybook. It proves that the package is complete: headers,
# libraries, dependencies and dsb_add_storybook(). Labelled `install` and left out of the
# default test presets because it configures and builds a second project; run it with
# `ctest --preset install`.
set(work "${CMAKE_CURRENT_BINARY_DIR}/install-test")
add_test(NAME install_consumer
    COMMAND "${CMAKE_COMMAND}"
        "-DDSB_BUILD_DIR=${PROJECT_BINARY_DIR}"
        "-DDSB_CONSUMER_DIR=${PROJECT_SOURCE_DIR}/examples/consumer"
        "-DDSB_WORK_DIR=${work}"
        "-DDSB_CONFIG=$<CONFIG>"
        "-DDSB_GENERATOR=${CMAKE_GENERATOR}"
        "-DDSB_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
        "-DDSB_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
        "-DDSB_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}"
        "-DDSB_GENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
        "-DDSB_GENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/RunInstallTest.cmake")
set_tests_properties(install_consumer PROPERTIES LABELS install TIMEOUT 900)
