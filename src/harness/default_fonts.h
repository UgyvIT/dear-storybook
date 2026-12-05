#pragma once

#include <imgui.h>

#include "dsb/harness/default_host_adapter.h"

namespace dsb::harness {

/// The size of the body and strong fonts; the monospace font is 1 px smaller to match their
/// visual weight.
inline constexpr float kDefaultFontSize = 14.0F;
inline constexpr float kMonospaceFontSize = 13.0F;

/// Adds the DefaultFont fonts to `atlas`, kBody first so it becomes the default font. Each
/// merges the Lucide icons, which take precedence over the text font's own private-use glyphs
/// (Inter has some in the same range). The embedded font bytes stay owned by dsb_assets.
void AddDefaultFonts(ImFontAtlas& atlas);

/// `font` in `atlas` as added by AddDefaultFonts, or null.
[[nodiscard]] ImFont* FindDefaultFont(const ImFontAtlas& atlas, DefaultFont font);

}  // namespace dsb::harness
