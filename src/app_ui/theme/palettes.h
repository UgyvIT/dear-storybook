#pragma once

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The dark chrome: near-black surfaces in untinted greys, a near-white accent.
[[nodiscard]] const Palette& DarkPalette() noexcept;
/// The light chrome: white panels on a pale grey, untinted, a near-black accent.
[[nodiscard]] const Palette& LightPalette() noexcept;

}  // namespace dsb::app_ui
