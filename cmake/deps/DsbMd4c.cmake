# md4c: the CommonMark parser behind the workbench's Docs panel, which turns component and
# story docs from Markdown into blocks it draws itself (with the GitHub table, strikethrough and
# autolink extensions). MIT licence.
#
# md4c's own CMake project builds md2html and an HTML renderer that we do not need, so the
# archive is only unpacked and src/md4c.c is compiled here as an object library. Its objects
# become part of dsb_app_ui (see dsb_target_link_md4c), so there is never an extra static
# library to install or export. Like all third-party code it gets none of our warning flags and
# no clang-tidy, and its header is a SYSTEM include.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(md4c
    URL "https://github.com/mity/md4c/archive/refs/tags/release-0.5.2.tar.gz"
    SHA256 "55d0111d48fb11883aaee91465e642b8b640775a4d6993c2d0e7a8092758ef21"
    # No such directory, so no CMakeLists.txt: FetchContent_MakeAvailable only unpacks.
    SOURCE_SUBDIR "dsb-sources-only")
FetchContent_MakeAvailable(md4c)

add_library(dsb_md4c OBJECT "${md4c_SOURCE_DIR}/src/md4c.c")
target_include_directories(dsb_md4c SYSTEM INTERFACE "$<BUILD_INTERFACE:${md4c_SOURCE_DIR}/src>")
set_target_properties(dsb_md4c PROPERTIES FOLDER third_party)

# dsb_target_link_md4c(<target>): compiles md4c into <target>, privately: its objects join the
# target's own and md4c.h becomes includable from the target's sources.
function(dsb_target_link_md4c target)
    target_sources(${target} PRIVATE "$<TARGET_OBJECTS:dsb_md4c>")
    target_include_directories(${target} SYSTEM PRIVATE
        "$<TARGET_PROPERTY:dsb_md4c,INTERFACE_INCLUDE_DIRECTORIES>")
endfunction()
