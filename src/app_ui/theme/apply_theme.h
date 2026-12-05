#pragma once

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Replaces `style` with the workbench's: sizes and radii from the design, every colour slot
/// from the palette, everything scaled by `tokens.scale` (sizes through ScaleAllSizes, fonts
/// through FontScaleDpi). Starting from a fresh ImGuiStyle makes it safe to call again when
/// the chrome theme or the display scale changes.
void ApplyTheme(const Tokens& tokens, ImGuiStyle& style);

/// The colour half of ApplyTheme.
void ApplyColors(const Palette& palette, ImGuiStyle& style);

/// The size half of ApplyTheme, unscaled.
void ApplyMetrics(ImGuiStyle& style);

}  // namespace dsb::app_ui
