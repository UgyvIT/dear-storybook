# CLI11: command line parsing for the dearstorybook executable. Header-only; linked privately
# through $<BUILD_INTERFACE:...>, so it never appears in the installed export set.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(CLI11
    URL "https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.7.2.tar.gz"
    SHA256 "46eef3101da70852ec7af026e09d485ccee81813331c8c6052d39344443b83da"
    FIND_PACKAGE_ARGS 2.7)

block()
    set(CLI11_PRECOMPILED OFF)
    set(CLI11_BUILD_TESTS OFF)
    set(CLI11_BUILD_EXAMPLES OFF)
    set(CLI11_BUILD_DOCS OFF)
    set(CLI11_INSTALL OFF)
    set(CLI11_SANITIZERS OFF)
    FetchContent_MakeAvailable(CLI11)
endblock()
