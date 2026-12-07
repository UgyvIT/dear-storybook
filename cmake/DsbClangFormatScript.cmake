# Script mode helper for the `format` and `format-check` targets.
#   cmake -DCLANG_FORMAT=<exe> -DMODE=fix|check -DROOT=<source dir> -P DsbClangFormatScript.cmake
# Formats the C++ files tracked by git, so build trees and fetched dependencies are never touched,
# wherever they are: untracked files count only once added, as .gitignore covers only /build/.
foreach(var IN ITEMS CLANG_FORMAT MODE ROOT)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "DsbClangFormatScript: ${var} is not set")
    endif()
endforeach()

find_package(Git QUIET REQUIRED)
execute_process(
    COMMAND "${GIT_EXECUTABLE}" ls-files --cached -- "*.h" "*.hpp" "*.cpp"
    WORKING_DIRECTORY "${ROOT}"
    OUTPUT_VARIABLE files
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)

string(REPLACE "\n" ";" files "${files}")
# A file deleted but not yet committed is still in the index; clang-format would fail on it as
# if it were unformatted.
list(FILTER files EXCLUDE REGEX "^$")
set(present "")
foreach(file IN LISTS files)
    if(EXISTS "${ROOT}/${file}")
        list(APPEND present "${file}")
    endif()
endforeach()
if(present STREQUAL "")
    return()
endif()

if(MODE STREQUAL "check")
    set(arguments --dry-run --Werror)
else()
    set(arguments -i)
endif()

execute_process(
    COMMAND "${CLANG_FORMAT}" --style=file ${arguments} ${present}
    WORKING_DIRECTORY "${ROOT}"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "clang-format reported unformatted files (run the `format` target)")
endif()
