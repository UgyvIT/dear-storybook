# dsb_enable_sanitizers()
#
# When DSB_ENABLE_SANITIZERS is ON, instruments every target defined afterwards (our own code and
# fetched dependencies alike, which AddressSanitizer needs to see container overflows) with
# AddressSanitizer and UndefinedBehaviorSanitizer. Call it before any dependency is added.
include_guard(GLOBAL)

function(dsb_enable_sanitizers)
    if(NOT DSB_ENABLE_SANITIZERS)
        return()
    endif()

    if(MSVC)
        add_compile_options(/fsanitize=address /Zi)
        message(STATUS "DearStorybook: AddressSanitizer enabled (MSVC)")
        return()
    endif()

    set(flags -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    add_compile_options(${flags})
    add_link_options(-fsanitize=address,undefined)
    message(STATUS "DearStorybook: AddressSanitizer and UndefinedBehaviorSanitizer enabled")
endfunction()
