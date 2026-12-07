#pragma once

#include "panels/sidebar_rows.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// How a row looks beyond what it shows.
struct RowLook {
  bool selected = false;   ///< The selected story: filled with bg_selected, its icon in accent.
  bool favourite = false;  ///< Keeps the star shown, in the accent colour.
  bool reveal = false;     ///< Scrolls the row into view when it is out of sight.
};

/// What the user did to a row this frame.
struct RowInput {
  bool pressed = false;    ///< Clicked, or Enter or Space with keyboard navigation.
  bool favourite = false;  ///< The star was clicked.
  bool collapse = false;   ///< Left arrow while the row has the keyboard focus.
  bool expand = false;     ///< Right arrow while the row has the keyboard focus.
};

/// Draws `row` at the cursor as one full-width tree row (Hit(metrics::kTreeRowHeight)) and reports
/// what the user did; the caller decides what that means. The row is a real ImGui item, so
/// keyboard navigation moves through the rows with Up and Down. Story rows show a star at their
/// right end while hovered, and always for favourites. Call it with the ID stack unique per
/// row and no item spacing: the rows touch, and a Selectable pads its box by half the spacing.
[[nodiscard]] RowInput DrawSidebarRow(const Tokens& tokens, const SidebarRow& row,
                                      const RowLook& look);

}  // namespace dsb::app_ui
