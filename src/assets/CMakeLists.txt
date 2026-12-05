# dsb_assets: the fonts compiled into DearStorybook and the Lucide icon names. No ImGui: the
# harness and the app load these bytes into their font atlases.
dsb_add_library(dsb_assets
    HEADERS
        "${PROJECT_SOURCE_DIR}/include/dsb/assets/fonts.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/assets/icons.h"
        "${PROJECT_SOURCE_DIR}/include/dsb/assets/icons_lucide.h"
    SOURCES
        fonts.cpp
        icons.cpp
        icons_lucide_table.cpp
    PRIVATE
        dsb_base)

set(fonts "${PROJECT_SOURCE_DIR}/assets/fonts")
dsb_embed_binary(dsb_assets FILE "${fonts}/Inter-Regular.ttf" FUNCTION InterRegular)
dsb_embed_binary(dsb_assets FILE "${fonts}/Inter-SemiBold.ttf" FUNCTION InterSemiBold)
dsb_embed_binary(dsb_assets FILE "${fonts}/JetBrainsMono-Regular.ttf" FUNCTION JetBrainsMonoRegular)
dsb_embed_binary(dsb_assets FILE "${fonts}/lucide.ttf" FUNCTION LucideIcons)
