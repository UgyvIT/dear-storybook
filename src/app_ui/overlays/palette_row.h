#pragma once

#include "palette_model.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// What the mouse did to a palette row.
struct PaletteRowInput {
  bool pressed = false;
  bool hovered = false;
};

/// The height of a palette row, at the current scale.
[[nodiscard]] float PaletteRowHeight(const Tokens& tokens);

/// One palette row across the available width: the item's icon, its title with the matched
/// characters in bold, and at the right its shortcut as a key cap or its category.
PaletteRowInput DrawPaletteRow(const Tokens& tokens, const PaletteItem& item,
                               const FuzzyMatch& match, bool selected);

}  // namespace dsb::app_ui
