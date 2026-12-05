# magic_enum: compile-time enum reflection, used to name enum values in controls, schemas,
# JSON args and code snippets.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(magic_enum
    URL "https://github.com/Neargye/magic_enum/archive/refs/tags/v0.10.0.tar.gz"
    SHA256 "931ff9bc24e6e0712d524692dc95943b2679048be7e1732b9637134f6f2a58c1"
    INSTALLED
    FIND_PACKAGE_ARGS 0.10)

block()
    set(MAGIC_ENUM_OPT_BUILD_EXAMPLES OFF)
    set(MAGIC_ENUM_OPT_BUILD_TESTS OFF)
    set(MAGIC_ENUM_OPT_INSTALL ${DSB_INSTALL})
    FetchContent_MakeAvailable(magic_enum)
endblock()
