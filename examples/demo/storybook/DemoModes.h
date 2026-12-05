#pragma once

#include "dsb/core/mode.h"

#include "demo/ui/Theme.h"

namespace demo::storybook {

/// The values the demo storybook offers on each mode axis: themes dark, light and
/// high-contrast; accents default (mono), blue, teal and violet; densities compact, normal and
/// spacious; locale en. The mono accent is called "default" because that is the accent of every
/// mode that names none.
[[nodiscard]] dsb::ModeSpace DemoModeSpace();

/// The demo::ui theme options for `mode`. A value outside DemoModeSpace() falls back to the
/// default of its axis, so a mode written for another host still draws.
[[nodiscard]] ui::ThemeOptions ThemeOptionsFor(const dsb::Mode& mode);

}  // namespace demo::storybook
