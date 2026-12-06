#pragma once

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Replaces `style` with the workbench's: sizes and radii from the design (sized for a finger
/// with `tokens.touch`), every colour slot from the palette, everything scaled by
/// `tokens.scale` (sizes through ScaleAllSizes, fonts through FontScaleDpi). Starting from a
/// fresh ImGuiStyle makes it safe to call again when the chrome theme, the display scale or
/// touch changes.
void ApplyTheme(const Tokens& tokens, ImGuiStyle& style);

/// The colour half of ApplyTheme.
void ApplyColors(const Palette& palette, ImGuiStyle& style);

/// The size half of ApplyTheme, unscaled. With `touch`, frames are metrics::kTouchTarget tall,
/// items further apart and scrollbars thin indicators, as a finger drags the content itself.
void ApplyMetrics(ImGuiStyle& style, bool touch = false);

}  // namespace dsb::app_ui
