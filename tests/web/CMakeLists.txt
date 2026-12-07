# The web page around a storybook, checked by reading it: these run natively, with the other
# tests. Checks in a browser (tools/check-web-mobile.sh) are separate and need Docker.
set(check "${CMAKE_CURRENT_SOURCE_DIR}/CheckShell.cmake")

add_test(NAME WebShell.PreparesTouchScreensAndNamesMissingFeatures
    COMMAND "${CMAKE_COMMAND}" "-DSHELL=${PROJECT_SOURCE_DIR}/cmake/web/shell.html" -P "${check}")

# The check must catch a page without them, or a passing run of the test above proves nothing.
add_test(NAME WebShell.CheckReportsADesktopOnlyPage
    COMMAND "${CMAKE_COMMAND}"
        "-DSHELL=${CMAKE_CURRENT_SOURCE_DIR}/data/desktop_only_shell.html" -P "${check}")
# A ';' unescaped would split the expression in two, and the semicolon would never be required.
set_tests_properties(WebShell.CheckReportsADesktopOnlyPage PROPERTIES
    PASS_REGULAR_EXPRESSION "lacks:.*user-scalable=no.*touch-action: none\;")

add_test(NAME WebShell.CheckTakesNoLookalikeForADeclaration
    COMMAND "${CMAKE_COMMAND}"
        "-DSHELL=${CMAKE_CURRENT_SOURCE_DIR}/data/lookalike_shell.html" -P "${check}")
set_tests_properties(WebShell.CheckTakesNoLookalikeForADeclaration PROPERTIES
    PASS_REGULAR_EXPRESSION "lacks:.*user-select: none\;.*height: 100dvh\;"
    FAIL_REGULAR_EXPRESSION "touch-action|user-scalable")

add_test(NAME WebShell.CheckTakesNoCommentForALine
    COMMAND "${CMAKE_COMMAND}"
        "-DSHELL=${CMAKE_CURRENT_SOURCE_DIR}/data/commented_shell.html" -P "${check}")
set_tests_properties(WebShell.CheckTakesNoCommentForALine PROPERTIES
    PASS_REGULAR_EXPRESSION "lacks:.*user-scalable=no.*touch-action: none\;"
    FAIL_REGULAR_EXPRESSION "user-select|height: 100dvh")

add_test(NAME WebShell.CheckReportsAPageUnderTheNotch
    COMMAND "${CMAKE_COMMAND}"
        "-DSHELL=${CMAKE_CURRENT_SOURCE_DIR}/data/notch_shell.html" -P "${check}")
set_tests_properties(WebShell.CheckReportsAPageUnderTheNotch PROPERTIES
    PASS_REGULAR_EXPRESSION "reaches past the safe area")

set_tests_properties(
    WebShell.PreparesTouchScreensAndNamesMissingFeatures
    WebShell.CheckReportsADesktopOnlyPage
    WebShell.CheckTakesNoLookalikeForADeclaration
    WebShell.CheckTakesNoCommentForALine
    WebShell.CheckReportsAPageUnderTheNotch
    PROPERTIES LABELS unit)
