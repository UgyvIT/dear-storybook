#pragma once

// Drawing the parts of demo::ui::Calendar: a day, an arrow button and the small labels.

#include <string_view>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Size.h"

namespace demo::ui::detail {

/// How one day of the grid shows. The band of a range spans [bandFrom, bandTo] of the cell's
/// width: the whole cell inside the range, the inner half at its ends.
struct DayLook {
  int day = 0;
  Size size = Size::Medium;
  bool endpoint = false;  ///< The picked day, or an end of the range: the accent fill.
  float bandFrom = 0.0F;
  float bandTo = 0.0F;
  bool today = false;  ///< Outlined, and in the heavier weight.
  bool hovered = false;
  bool held = false;
  bool outside = false;   ///< A day of the neighbouring month.
  bool disabled = false;  ///< Cannot be picked: struck through.
  bool marked = false;    ///< A dot under the number.
};

/// Draws a day in the square at `min` with side `side`.
void DrawDay(ImDrawList& list, ImVec2 min, float side, const DayLook& look);

/// Draws an arrow button to a neighbouring month in the square at `min`.
void DrawArrowButton(ImDrawList& list, ImVec2 min, float side, ChevronDirection direction,
                     bool hovered, bool held);

/// Draws `text` centred in the box at `min` of `size`, in the current font.
void DrawCentred(ImDrawList& list, ImVec2 min, ImVec2 size, ImU32 color, std::string_view text);

}  // namespace demo::ui::detail
