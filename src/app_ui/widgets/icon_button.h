#pragma once

#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

struct IconButtonOptions {
  bool selected = false;       ///< A toggle that is on: accent icon on the selection colour.
  std::string_view tooltip{};  ///< Names the action: the button has no text of its own.
  std::string_view keys{};     ///< The action's shortcut, shown in the tooltip.
  float size =
      0.0F;  ///< The square's side in unscaled pixels (see Tokens::Hit); 0 = the frame height.
};

/// A square, borderless button showing one Lucide icon. The background appears only on hover,
/// press or when selected, so a row of them reads as a quiet toolbar. Returns whether it was
/// clicked (or activated with the keyboard).
bool IconButton(const Tokens& tokens, const char* id, char32_t icon,
                const IconButtonOptions& options = {});

}  // namespace dsb::app_ui
