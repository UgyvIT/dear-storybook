#pragma once

// Where the parts of demo::ui::Calendar go.

#include <imgui.h>

#include "CalendarDates.h"

namespace demo::ui::detail {

/// Rows of the calendar, each one day tall: the header, the weekday names and six weeks.
inline constexpr int kRows = 8;
inline constexpr int kFirstWeekRow = 2;

/// Square cells, a gap under the header, and a column of week numbers before the days when
/// they are shown.
struct Grid {
  ImVec2 origin{};
  float side = 0.0F;
  float gap = 0.0F;
  int lead = 0;  ///< 1 with week numbers.

  [[nodiscard]] float Width() const { return side * static_cast<float>(kWeekDays + lead); }
  [[nodiscard]] float Height() const { return (side * static_cast<float>(kRows)) + gap; }
  /// The top-left corner of the cell in `column` (0 for the week numbers, when shown) of `row`.
  [[nodiscard]] ImVec2 At(int column, int row) const {
    return {origin.x + (side * static_cast<float>(column)),
            origin.y + (side * static_cast<float>(row)) + (row > 0 ? gap : 0.0F)};
  }
  /// The top-left corner of grid cell `cell`, 0 to 41 row by row.
  [[nodiscard]] ImVec2 Day(int cell) const {
    return At(lead + (cell % kWeekDays), kFirstWeekRow + (cell / kWeekDays));
  }
  /// The top-left corner of the arrow to the next month; the previous month's is At(0, 0).
  [[nodiscard]] ImVec2 NextArrow() const { return {origin.x + Width() - side, origin.y}; }
};

}  // namespace demo::ui::detail
