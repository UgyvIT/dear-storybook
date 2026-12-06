#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/core/mode.h"

namespace dsb::app_ui {

/// An axis of the story's mode that the workbench lets the user pick.
enum class ModeAxis : std::uint8_t { kTheme, kAccent, kDensity, kLocale, kScale, kViewport };

/// One axis offered as a choice, as the toolbar's pills and the compact layout's mode sheet
/// show it.
struct ModeChoice {
  ModeAxis axis = ModeAxis::kTheme;
  std::string_view label;          ///< "Theme".
  std::vector<std::string> names;  ///< The values as shown: "dark", "125%", "auto".
  int selected = 0;                ///< The mode's value, an index into `names`.
};

/// The axes `space` offers more than one value for, in the toolbar's order (theme, accent,
/// density, locale, scale, viewport), with `mode`'s values selected. The viewport's first
/// value is "auto", then the presets. A value of `mode` that `space` does not list (a scale or
/// a viewport size of its own: "175%", "800x600") follows the listed ones, selected.
[[nodiscard]] std::vector<ModeChoice> ModeChoices(const ModeSpace& space, const Mode& mode);

/// Sets `axis` of `mode` to the value at `index` of its choice's names; the mode's own value,
/// listed after the space's, leaves it as it is.
void PickModeValue(const ModeSpace& space, ModeAxis axis, int index, Mode& mode);

/// "theme", "scale", ...: a stable name for widget ids.
[[nodiscard]] std::string_view ModeAxisId(ModeAxis axis) noexcept;

}  // namespace dsb::app_ui
