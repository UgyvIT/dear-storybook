#pragma once

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Adds the workbench fonts to `atlas` (DearStorybook's default fonts, the faces the hosted
/// stories use too) unless they are already there, and returns them.
[[nodiscard]] Fonts LoadFonts(ImFontAtlas& atlas);

}  // namespace dsb::app_ui
