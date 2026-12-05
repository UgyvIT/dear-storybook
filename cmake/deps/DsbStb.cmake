# stb: PNG decoding (stb_image.h) and encoding (stb_image_write.h) for snapshots, implemented once
# in src/image/stb_impl.cpp; the font tests also read the embedded fonts with stb_truetype.h.
# stb has no releases, so a commit is pinned. The target is linked privately and through $<BUILD_INTERFACE:...>, so it never
# appears in the installed export set.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(stb
    URL "https://github.com/nothings/stb/archive/6b5799bae8a1fe3792691ef4b72ae26434c3e799.tar.gz"
    SHA256 "87e9ecd2d2e0cb8fa35bf5a93ea6ca3999595ea4f0a4738ed1aac0a34cbd4da9")
FetchContent_MakeAvailable(stb)

add_library(dsb_stb INTERFACE)
target_include_directories(dsb_stb SYSTEM INTERFACE "${stb_SOURCE_DIR}")
