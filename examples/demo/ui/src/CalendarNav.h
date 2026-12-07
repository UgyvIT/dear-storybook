#pragma once

// Where demo::ui::Calendar can go: the days and months its limits allow, and the keyboard's
// month paging.

#include <string>

#include "CalendarDates.h"
#include "demo/ui/Calendar.h"

namespace demo::ui::detail {

/// "6 December 2026".
[[nodiscard]] std::string LongDate(const Date& date);

/// Why `day` cannot be picked under the limits of `props`; empty when it can.
[[nodiscard]] std::string Unavailable(const Date& day, const CalendarProps& props);

/// The day of `day`'s month nearest to it that can be picked, the earlier of two as near;
/// `day` itself when it can be, or when no day of its month can.
[[nodiscard]] Date NearestAvailable(const Date& day, const CalendarProps& props);

/// The month `months` away from `shown` (before it, if negative), kept within the months that
/// hold a day that can be picked, between `props.earliest` and `props.latest` and on a weekday
/// if asked; `shown` itself when the limits allow no move that way.
[[nodiscard]] YearMonth Reachable(YearMonth shown, int months, const CalendarProps& props);

/// The months that the keyboard asks to move this frame: PageUp and PageDown by a month, with
/// Shift by a year; 0 for none. Call it only while a day of the calendar has keyboard focus: it
/// claims the keys, so that Dear ImGui's own navigation leaves them alone.
[[nodiscard]] int PagedMonths();

/// Asks for `date` to take keyboard focus in the calendar's next frame, which shows it if the
/// caller follows the move. Call it, TakeFocus and ForgetFocusRequest inside the calendar's own
/// id.
void RequestFocus(const Date& date);

/// Whether `date` was asked to take keyboard focus; the request is then forgotten.
[[nodiscard]] bool TakeFocus(const Date& date);

/// Forgets a request no day took: the caller did not show the month it was for, and the date
/// must not take the focus whenever it is shown later, by other means.
void ForgetFocusRequest();

}  // namespace demo::ui::detail
