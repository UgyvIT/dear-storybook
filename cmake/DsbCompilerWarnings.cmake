# dsb_target_warnings(<target>)
#
# Applies the DearStorybook warning profile to one of our own targets. Third-party code is never
# compiled with these flags; its headers are consumed as SYSTEM includes instead.
include_guard(GLOBAL)

set(_dsb_gnu_like_warnings
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wsign-conversion
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Woverloaded-virtual
    -Wformat=2
    -Wimplicit-fallthrough
    -Wmisleading-indentation
    -Wunused)

set(_dsb_gcc_only_warnings
    -Wduplicated-cond
    -Wduplicated-branches
    -Wlogical-op)

set(_dsb_msvc_warnings
    /W4
    /permissive-
    /w14242   # conversion, possible loss of data
    /w14254   # larger bit field to smaller bit field
    /w14263   # member function does not override a base class virtual
    /w14265   # class has virtual functions but a non-virtual destructor
    /w14287   # unsigned/negative constant mismatch
    /w14296   # expression is always true/false
    /w14311   # pointer truncation
    /w14826   # sign-extended conversion
    /w14905   # wide string literal cast to LPSTR
    /w14928)  # illegal copy-initialization

function(dsb_target_warnings target)
    set(gnu_cxx "$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>")
    set(gcc_cxx "$<COMPILE_LANG_AND_ID:CXX,GNU>")
    set(msvc_cxx "$<COMPILE_LANG_AND_ID:CXX,MSVC>")

    target_compile_options(${target} PRIVATE
        "$<${gnu_cxx}:${_dsb_gnu_like_warnings}>"
        "$<${gcc_cxx}:${_dsb_gcc_only_warnings}>"
        "$<${msvc_cxx}:${_dsb_msvc_warnings}>")

    if(DSB_WARNINGS_AS_ERRORS)
        target_compile_options(${target} PRIVATE
            "$<${gnu_cxx}:-Werror>"
            "$<${msvc_cxx}:/WX>")
    endif()
endfunction()
