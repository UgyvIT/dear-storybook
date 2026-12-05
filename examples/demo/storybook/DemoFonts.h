#pragma once

#include <imgui.h>

#include "demo/ui/Theme.h"

namespace demo::storybook {

/// Adds the fonts demo::ui is designed with to `atlas`: Inter Regular (the default font),
/// Inter SemiBold and JetBrains Mono, from the fonts DearStorybook embeds. Each merges the
/// Lucide icons, so an icon glyph can go into any demo::ui text, such as a button's icon prop.
void AddDemoFonts(ImFontAtlas& atlas);

/// The fonts AddDemoFonts added to `atlas`; all null when it has not run there.
[[nodiscard]] ui::ThemeFonts FindDemoFonts(const ImFontAtlas& atlas);

}  // namespace demo::storybook
