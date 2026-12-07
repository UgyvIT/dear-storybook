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

# In batches: all the names on one command line would pass Windows' limit of 32767 characters.
set(batch_size 100)
list(LENGTH present count)
math(EXPR last "${count} - 1")
set(failed FALSE)
foreach(start RANGE 0 ${last} ${batch_size})
    list(SUBLIST present ${start} ${batch_size} batch)
    execute_process(
        COMMAND "${CLANG_FORMAT}" --style=file ${arguments} ${batch}
        WORKING_DIRECTORY "${ROOT}"
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        set(failed TRUE)
    endif()
endforeach()
# clang-format's own messages, above, say which: a file not formatted, or a failure of its own
# (an option of .clang-format it does not know, say), which the `format` target would not fix.
if(failed)
    message(FATAL_ERROR "clang-format found unformatted files or failed; see its messages above "
                        "(the `format` target formats the files)")
endif()
