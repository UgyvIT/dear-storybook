# Fails when the page around a web storybook lacks what phones and older browsers need, or
# reaches past a phone's safe area:
#   cmake -DSHELL=<shell.html> -P CheckShell.cmake
# The lines are the ones cmake/web/shell.html explains; a missing one shows up on a phone as a
# page that zooms, scrolls or selects itself instead of the workbench, or stays blank.
if(NOT DEFINED SHELL)
    message(FATAL_ERROR "CheckShell: SHELL is not set")
endif()
file(READ "${SHELL}" page)

# `text` without what lies between each `open` and the `close` after it, an unclosed one to the
# end: the page's comments explain its lines and may quote them, and a line removed must not pass
# for its comment.
function(strip_comments text open close out)
    string(LENGTH "${close}" close_length)
    set(kept "")
    string(FIND "${text}" "${open}" start)
    while(NOT start EQUAL -1)
        string(SUBSTRING "${text}" 0 ${start} before)
        string(APPEND kept "${before}")
        string(SUBSTRING "${text}" ${start} -1 text)
        string(FIND "${text}" "${close}" end)
        if(end EQUAL -1)
            set(text "")
            break()
        endif()
        math(EXPR after "${end} + ${close_length}")
        string(SUBSTRING "${text}" ${after} -1 text)
        string(FIND "${text}" "${open}" start)
    endwhile()
    set(${out} "${kept}${text}" PARENT_SCOPE)
endfunction()
strip_comments("${page}" "<!--" "-->" page)
strip_comments("${page}" "/*" "*/" page)

# The workbench does not keep its controls out of a notch or from under the home indicator, so
# the page must stay inside the safe area that the browser gives it.
string(FIND "${page}" "viewport-fit=cover" covered)
if(NOT covered EQUAL -1)
    message(FATAL_ERROR "CheckShell: ${SHELL} reaches past the safe area (viewport-fit=cover)")
endif()

set(required
    # The browser neither zooms nor pans the page; the keyboard resizes it.
    "user-scalable=no"
    "maximum-scale=1"
    "interactive-widget=resizes-content"
    # Missing browser features are named before the storybook loads.
    "WebAssembly.validate(kTryCatchAll)"
    "getContext(\"webgl2\")"
    "noInitialRun: missing !== null"
    # What tools/check-web-mobile.sh reads.
    "Module.dsbState = ")
# CSS declarations, each found whole: user-select: none is not the end of
# -webkit-user-select: none, nor height: 100dvh the end of min-height: 100dvh. Written without
# their semicolons, which would split the list.
set(declarations
    # Touches belong to the workbench.
    "overscroll-behavior: none"
    "touch-action: none"
    "user-select: none"
    "-webkit-tap-highlight-color: transparent"
    "-webkit-touch-callout: none"
    # The canvas fills what is visible, without the collapsing address bar.
    "height: 100dvh")

set(missing "")
foreach(fragment IN LISTS required)
    string(FIND "${page}" "${fragment}" at)
    if(at EQUAL -1)
        string(APPEND missing "\n  ${fragment}")
    endif()
endforeach()
foreach(declaration IN LISTS declarations)
    # Not the end of a longer property's name, and ended by its semicolon.
    if(NOT page MATCHES "(^|[^-a-z])${declaration}[ \t]*\;")
        string(APPEND missing "\n  ${declaration};")
    endif()
endforeach()
if(missing)
    message(FATAL_ERROR "CheckShell: ${SHELL} lacks:${missing}")
endif()

