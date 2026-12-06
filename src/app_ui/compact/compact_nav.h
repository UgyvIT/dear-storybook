#pragma once

#include <optional>
#include <span>
#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// One place in the compact layout's bottom bar.
struct NavItem {
  std::string_view id;  ///< What it shows: a panel's Id, or "more".
  std::string_view label;
  char32_t icon = 0;
};

/// The bottom bar's height: 56 unscaled pixels, room for a thumb.
[[nodiscard]] float BottomBarHeight(const Tokens& tokens);

/// The compact layout's bottom bar across the bottom of the window: `items` side by side, equally
/// wide, each an icon over its label, `active` on the selection's neutral background in the
/// semibold face (no strip, no colour).
/// Returns the id of the item tapped this frame.
[[nodiscard]] std::optional<std::string_view> DrawBottomBar(const Tokens& tokens,
                                                            std::span<const NavItem> items,
                                                            std::string_view active);

}  // namespace dsb::app_ui
