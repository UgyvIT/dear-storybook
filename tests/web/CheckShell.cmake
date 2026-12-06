# Fails when the page around a web storybook lacks what phones and older browsers need:
#   cmake -DSHELL=<shell.html> -P CheckShell.cmake
# The lines are the ones cmake/web/shell.html explains; a missing one shows up on a phone as a
# page that zooms, scrolls or selects itself instead of the workbench, or stays blank.
if(NOT DEFINED SHELL)
    message(FATAL_ERROR "CheckShell: SHELL is not set")
endif()
file(READ "${SHELL}" page)

set(required
    # The browser neither zooms nor pans the page; the keyboard resizes it.
    "user-scalable=no"
    "maximum-scale=1"
    "viewport-fit=cover"
    "interactive-widget=resizes-content"
    # Touches belong to the workbench.
    "overscroll-behavior: none;"
    "touch-action: none;"
    "user-select: none;"
    "-webkit-tap-highlight-color: transparent;"
    "-webkit-touch-callout: none;"
    # The canvas fills what is visible, without the collapsing address bar.
    "height: 100dvh;"
    # Missing browser features are named before the storybook loads.
    "WebAssembly.validate(kTryCatchAll)"
    "getContext(\"webgl2\")"
    "noInitialRun: missing !== null"
    # What tools/check-web-mobile.sh reads.
    "Module.dsbState = ")

set(missing "")
foreach(fragment IN LISTS required)
    string(FIND "${page}" "${fragment}" at)
    if(at EQUAL -1)
        string(APPEND missing "\n  ${fragment}")
    endif()
endforeach()
if(missing)
    message(FATAL_ERROR "CheckShell: ${SHELL} lacks:${missing}")
endif()
