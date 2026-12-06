# Fails when the page around a web storybook lacks what phones and older browsers need, or
# reaches past a phone's safe area:
#   cmake -DSHELL=<shell.html> -P CheckShell.cmake
# The lines are the ones cmake/web/shell.html explains; a missing one shows up on a phone as a
# page that zooms, scrolls or selects itself instead of the workbench, or stays blank.
if(NOT DEFINED SHELL)
    message(FATAL_ERROR "CheckShell: SHELL is not set")
endif()
file(READ "${SHELL}" page)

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

