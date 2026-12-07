# Fails when a C++ source under a directory includes a header it must not:
#   cmake -DDIRECTORY=<dir> -DFORBIDDEN=<regex> -DREASON=<text> -P CheckIncludes.cmake
# FORBIDDEN is matched against the path between the quotes or angle brackets of each #include.
# A directory without C++ sources is an error, so that a wrong path cannot pass unnoticed.
foreach(var IN ITEMS DIRECTORY FORBIDDEN REASON)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "CheckIncludes: ${var} is not set")
    endif()
endforeach()
if(NOT IS_DIRECTORY "${DIRECTORY}")
    message(FATAL_ERROR "CheckIncludes: '${DIRECTORY}' is not a directory")
endif()

file(GLOB_RECURSE sources LIST_DIRECTORIES false
    "${DIRECTORY}/*.h" "${DIRECTORY}/*.hh" "${DIRECTORY}/*.hpp" "${DIRECTORY}/*.hxx"
    "${DIRECTORY}/*.inl" "${DIRECTORY}/*.ipp"
    "${DIRECTORY}/*.c" "${DIRECTORY}/*.cc" "${DIRECTORY}/*.cpp" "${DIRECTORY}/*.cxx")
list(SORT sources)
if(NOT sources)
    message(FATAL_ERROR "CheckIncludes: no C++ sources under '${DIRECTORY}'")
endif()

set(violations "")
foreach(source IN LISTS sources)
    file(STRINGS "${source}" includes REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]")
    file(RELATIVE_PATH relative "${DIRECTORY}" "${source}")
    foreach(line IN LISTS includes)
        if(NOT line MATCHES "#[ \t]*include[ \t]*[<\"]([^>\"]+)[>\"]")
            continue()
        endif()
        set(header "${CMAKE_MATCH_1}")  # the next MATCHES resets CMAKE_MATCH_1
        if(header MATCHES "${FORBIDDEN}")
            string(APPEND violations "\n  ${relative}: #include \"${header}\"")
        endif()
    endforeach()
endforeach()

if(violations)
    message(FATAL_ERROR
        "CheckIncludes: forbidden includes under ${DIRECTORY} (${REASON}):${violations}")
endif()
list(LENGTH sources count)
message(STATUS "CheckIncludes: ${count} files under ${DIRECTORY}, none includes '${FORBIDDEN}'")
