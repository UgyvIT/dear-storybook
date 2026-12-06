#pragma once

// Calendar arithmetic for demo::ui::Calendar, on std::chrono's proleptic Gregorian calendar.

#include <compare>
#include <string_view>

#include "demo/ui/Calendar.h"

namespace demo::ui::detail {

/// The number of days and weeks a month grid shows: six rows, so the calendar never resizes.
inline constexpr int kGridDays = 42;
inline constexpr int kWeekDays = 7;

/// A month of a year.
struct YearMonth {
  int year = 0;
  int month = 0;                                       ///< 1 to 12.
  auto operator<=>(const YearMonth&) const = default;  // in calendar order
};

/// `shown` within the calendar's range: years 1 to 9999, months 1 to 12.
[[nodiscard]] YearMonth Clamped(YearMonth shown);

/// The month `months` after `shown` (before, if negative).
[[nodiscard]] YearMonth Step(YearMonth shown, int months);

/// The number of days in `month`: 28 to 31.
[[nodiscard]] int DaysIn(YearMonth month);

/// Whether `date` names a day that exists.
[[nodiscard]] bool IsValid(const Date& date);

/// The day in cell `cell` (0 to 41, row by row) of the grid of `shown`: the grid starts on the
/// `start` day of the week on or before the 1st.
[[nodiscard]] Date GridDay(YearMonth shown, WeekStart start, int cell);

/// Saturday or Sunday.
[[nodiscard]] bool IsWeekend(const Date& date);

/// The ISO 8601 week number of `date`: weeks start on Monday, and week 1 holds the year's first
/// Thursday.
[[nodiscard]] int IsoWeek(const Date& date);

/// "January" to "December".
[[nodiscard]] std::string_view MonthName(int month);

/// The two-letter name of the weekday in grid column `column`: "Mo" to "Su".
[[nodiscard]] std::string_view WeekdayName(WeekStart start, int column);

}  // namespace demo::ui::detail
