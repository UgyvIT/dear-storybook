#pragma once

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The dark chrome: near-black blue-grey surfaces, an indigo accent.
[[nodiscard]] const Palette& DarkPalette() noexcept;
/// The light chrome: white panels on a pale grey, a deeper indigo accent.
[[nodiscard]] const Palette& LightPalette() noexcept;

}  // namespace dsb::app_ui
