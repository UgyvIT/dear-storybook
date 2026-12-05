# Tests of the build helpers in cmake/.

dsb_add_test(dsb_cmake_tests
    SOURCES
        embed_test.cpp)
dsb_embed_binary(dsb_cmake_tests
    FILE data/embed_sample.bin
    FUNCTION EmbedSample
    NAMESPACE dsb::testing)

# The embed script refuses empty files, which would otherwise compile to an empty array.
add_test(NAME DsbEmbedScript.RejectsEmptyFiles
    COMMAND "${CMAKE_COMMAND}"
        "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/data/empty.bin"
        "-DSOURCE=${CMAKE_CURRENT_BINARY_DIR}/empty_embed/empty.cpp"
        "-DHEADER=${CMAKE_CURRENT_BINARY_DIR}/empty_embed/empty.h"
        -DINCLUDE=empty.h
        -DNAMESPACE=dsb::testing
        -DFUNCTION=Empty
        -P "${PROJECT_SOURCE_DIR}/cmake/DsbEmbedScript.cmake")
set_tests_properties(DsbEmbedScript.RejectsEmptyFiles PROPERTIES
    LABELS unit
    PASS_REGULAR_EXPRESSION "refusing to embed the empty file")
