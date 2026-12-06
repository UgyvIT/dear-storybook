// Stories of demo::ui::Calendar: the default month, a picked day, a range, week numbers, a
// Sunday-first week, bookable days with limits, marked events, and every size. The render
// writes picks and month changes back into the props.

#include "demo/ui/Calendar.h"

#include <array>
#include <format>
#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Calendar;
using ui::CalendarMode;
using ui::CalendarProps;
using ui::Date;

constexpr std::string_view kDoc =
    R"md(A calendar picks a day, or a range of days, from a month grid: a due date, the nights of a
booking, the period of a report. The arrows move to the neighbouring months; the grid always
has six rows, so the calendar keeps its size.

The picked day takes the accent and a range's inner days a neutral band. **Today** is outlined;
it is a prop, not the clock, so that the same props always draw the same picture. Days before
`earliest`, after `latest` or on a weekend with `disableWeekends` are struck through and say
why in a tooltip; the arrows stop at the months that hold days to pick. **Marked** days carry
a dot: events, deadlines. Every day takes keyboard focus: the arrow keys move between days,
Enter picks one, and PageUp and PageDown turn the month (with Shift, the year).

In **Range** mode the first click starts a range and the second ends it, in either order; the
band follows the mouse in between. The calendar is controlled: write the selection and the
month back from the result.

```cpp
const auto due = demo::ui::Calendar("##due", {.year = shown.year, .month = shown.month,
                                              .selected = task.due});
if (due.picked) {
  task.due = due.selected;
}
shown = {due.year, due.month};
```
)md";

constexpr Date kToday{.year = 2026, .month = 12, .day = 6};

constexpr std::array<Date, 5> kEvents{{{.year = 2026, .month = 12, .day = 2},
                                       {.year = 2026, .month = 12, .day = 9},
                                       {.year = 2026, .month = 12, .day = 14},
                                       {.year = 2026, .month = 12, .day = 22},
                                       {.year = 2026, .month = 12, .day = 31}}};

std::string IsoDate(const Date& date) {
  return std::format("{:04}-{:02}-{:02}", date.year, date.month, date.day);
}

// The calendar is controlled: picks and month changes are written back, so it can be used.
void Apply(const ui::CalendarResult& result, CalendarProps& props, dsb::Ctx& ctx) {
  if (result.moved) {
    props.year = result.year;
    props.month = result.month;
    ctx.Action("moved", std::format("{:04}-{:02}", result.year, result.month));
  }
  if (result.picked) {
    props.selected = result.selected;
    props.rangeEnd = result.rangeEnd;
    const bool range = result.rangeEnd.day != 0;
    ctx.Action("picked", range ? IsoDate(result.selected) + " to " + IsoDate(result.rangeEnd)
                               : IsoDate(result.selected));
  }
}

void DrawCalendar(CalendarProps& props, dsb::Ctx& ctx) {
  Apply(Calendar("##calendar", props), props, ctx);
}

// Every size side by side, from small to large.
void DrawSizes(CalendarProps& props, dsb::Ctx& ctx) {
  for (const ui::Size size : dsb::EnumValues<ui::Size>()) {
    CalendarProps shown = props;
    shown.size = size;
    if (size != ui::Size::Small) {
      ImGui::SameLine();
    }
    Apply(Calendar(dsb::Id(size), shown), props, ctx);
  }
}

const dsb::Component<CalendarProps> kCalendar{
    .title = "Inputs/Calendar",
    .doc = kDoc,
    .render = DrawCalendar,
    .stories = {
        {.name = "Default"},
        {.name = "Picked day",
         .args =
             [](CalendarProps& p) {
               p.today = kToday;
               p.selected = {.year = 2026, .month = 12, .day = 18};
             }},
        {.name = "Range",
         .doc = "A range from the 8th to the 19th: its inner days share a neutral band.",
         .args =
             [](CalendarProps& p) {
               p.mode = CalendarMode::Range;
               p.today = kToday;
               p.selected = {.year = 2026, .month = 12, .day = 8};
               p.rangeEnd = {.year = 2026, .month = 12, .day = 19};
             }},
        {.name = "Week numbers",
         .args =
             [](CalendarProps& p) {
               p.weekNumbers = true;
               p.today = kToday;
             }},
        {.name = "Sunday first",
         .args =
             [](CalendarProps& p) {
               p.weekStart = ui::WeekStart::Sunday;
               p.weekNumbers = true;
             }},
        {.name = "Bookable days",
         .doc = "Only weekdays from the 7th to the 23rd can be picked; the rest is struck through, "
                "and "
                "the arrows are off, as no other month holds a day to pick.",
         .args =
             [](CalendarProps& p) {
               p.today = kToday;
               p.earliest = {.year = 2026, .month = 12, .day = 7};
               p.latest = {.year = 2026, .month = 12, .day = 23};
               p.disableWeekends = true;
               p.outsideDays = false;
             }},
        {.name = "With events",
         .doc = "Marked days carry a dot; the picked one keeps it, in the colour on the accent.",
         .args =
             [](CalendarProps& p) {
               p.today = kToday;
               p.marked = kEvents;
               p.selected = kEvents[2];
             }},
        {.name = "All sizes",
         .doc = "Small, Medium and Large: the side of a day follows the control height.",
         .render = DrawSizes},
    }};

}  // namespace
}  // namespace demo::storybook
