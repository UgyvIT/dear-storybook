#pragma once

#include <compare>
#include <span>

#include "demo/ui/Size.h"

namespace demo::ui {

/// A day of the Gregorian calendar. A Date whose day is 0 is no date: "nothing selected".
struct Date {
  int year = 0;
  int month = 0;  ///< 1 to 12.
  int day = 0;    ///< 1 to the length of the month; 0 for no date.

  auto operator<=>(const Date&) const = default;  // in calendar order
};

template <class V>
void Describe(Date& d, V& v) {
  v.field("year", d.year).range(0, 9999);
  v.field("month", d.month).range(0, 12);
  v.field("day", d.day).range(0, 31).doc("0 for no date.");
}

/// What a click picks.
enum class CalendarMode {
  Single,  ///< One day.
  Range,   ///< A first and a last day: the first click starts the range, the second ends it.
};

/// The first column of the grid.
enum class WeekStart {
  Monday,  ///< ISO 8601, most of Europe.
  Sunday,  ///< The Americas, Japan.
};

struct CalendarProps {
  int year = 2026;  ///< The month shown.
  int month = 12;   ///< 1 to 12.
  CalendarMode mode = CalendarMode::Single;
  Date selected{};  ///< The picked day, or the first day of a range; none by default.
  Date rangeEnd{};  ///< The last day of a range, in Range mode.
  /// Marked as today. A prop, not the clock, so the same props always draw the same picture.
  Date today{};
  Date earliest{};  ///< The first day that can be picked; none for no limit.
  Date latest{};    ///< The last day that can be picked; none for no limit.
  bool disableWeekends = false;
  std::span<const Date> marked{};  ///< Days with a dot under the number: events, deadlines.
  WeekStart weekStart = WeekStart::Monday;
  bool weekNumbers = false;  ///< ISO 8601 week numbers before each row.
  bool outsideDays = true;   ///< The neighbouring months' days fill the grid, and can be picked.
  Size size = Size::Medium;
};

struct CalendarResult {
  bool picked = false;  ///< The user picked a day this frame.
  Date selected{};      ///< The selection after this frame: write it back into the props.
  Date rangeEnd{};
  bool moved = false;  ///< The user moved to another month this frame.
  int year = 0;        ///< The month shown after this frame: write it back into the props.
  int month = 0;
  Date hovered{};  ///< The day under the mouse; none otherwise.
};

/// A month grid for picking a day or a range of days, with arrows to the neighbouring months.
/// Six rows always, so that the calendar keeps its size from month to month. The picked day
/// takes the accent, a range's inner days a neutral band, today an outline; days that cannot be
/// picked are dimmed and say why in a tooltip, and the arrows stop at the months the limits
/// allow. Every day takes keyboard focus: the arrow keys move between days, Enter picks one,
/// PageUp and PageDown turn the month (with Shift, the year). The calendar is controlled: it shows
/// the props and reports a new selection or month in the result. `id` is the Dear ImGui id, unique
/// in the window ("##due-date").
CalendarResult Calendar(const char* id, const CalendarProps& props = {});

template <class V>
void Describe(CalendarProps& p, V& v) {
  v.field("year", p.year).range(1, 9999).doc("The month shown.");
  v.field("month", p.month).range(1, 12);
  v.field("mode", p.mode).doc("One day, or a first and a last day.");
  v.field("selected", p.selected).doc("The picked day, or the first day of a range.");
  v.field("rangeEnd", p.rangeEnd).doc("The last day of a range.");
  v.field("today", p.today)
      .doc("Outlined. A prop, so that the picture does not depend on the clock.");
  v.field("earliest", p.earliest).doc("Days before it cannot be picked.");
  v.field("latest", p.latest).doc("Days after it cannot be picked.");
  v.field("disableWeekends", p.disableWeekends);
  v.field("marked", p.marked).doc("Days with a dot: events, deadlines.");
  v.field("weekStart", p.weekStart);
  v.field("weekNumbers", p.weekNumbers).doc("ISO 8601 week numbers before each row.");
  v.field("outsideDays", p.outsideDays).doc("Fill the grid with the neighbouring months' days.");
  v.field("size", p.size).doc("The side of a day.");
}

}  // namespace demo::ui
