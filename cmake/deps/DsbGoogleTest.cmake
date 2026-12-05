# GoogleTest and GoogleMock: the unit-test framework. Only needed when DSB_BUILD_TESTS is ON.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(googletest
    URL "https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz"
    SHA256 "6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5"
    FIND_PACKAGE_ARGS NAMES GTest)

block()
    set(INSTALL_GTEST OFF)
    set(BUILD_GMOCK ON)
    set(gtest_force_shared_crt ON)  # match the dynamic MSVC runtime CMake uses by default
    FetchContent_MakeAvailable(googletest)
endblock()
