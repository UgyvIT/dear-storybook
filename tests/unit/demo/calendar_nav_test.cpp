#include <gtest/gtest.h>

#include "CalendarNav.h"
#include "demo/ui/Calendar.h"

namespace demo::ui::detail {
namespace {

constexpr Date Day(int year, int month, int day) {
  return {.year = year, .month = month, .day = day};
}

TEST(CalendarReachable, StepsByTheMonthsAsked) {
  const CalendarProps props;
  EXPECT_EQ(Reachable({.year = 2027, .month = 2}, -1, props), (YearMonth{2027, 1}));
  EXPECT_EQ(Reachable({.year = 2027, .month = 2}, 12, props), (YearMonth{2028, 2}));
}

TEST(CalendarReachable, StopsAtTheMonthsOfTheLimits) {
  CalendarProps props;
  props.earliest = Day(2026, 12, 7);
  props.latest = Day(2027, 1, 15);
  EXPECT_EQ(Reachable({.year = 2027, .month = 1}, -12, props), (YearMonth{2026, 12}));
  EXPECT_EQ(Reachable({.year = 2027, .month = 1}, 1, props), (YearMonth{2027, 1}));
}

// From Saturday 30 January 2027 on, without weekends, January holds no day to pick, nor does
// May before Sunday the 2nd: the calendar went there, its arrow enabled, and the keyboard's
// focus onto a disabled day.
TEST(CalendarReachable, SkipsAMonthAtALimitWithNoDayToPick) {
  CalendarProps props;
  props.disableWeekends = true;
  props.earliest = Day(2027, 1, 30);
  props.latest = Day(2027, 5, 2);
  EXPECT_EQ(Reachable({.year = 2027, .month = 2}, -1, props), (YearMonth{2027, 2}));
  EXPECT_EQ(Reachable({.year = 2027, .month = 4}, -12, props), (YearMonth{2027, 2}));
  EXPECT_EQ(Reachable({.year = 2027, .month = 4}, 1, props), (YearMonth{2027, 4}));
  EXPECT_EQ(Reachable({.year = 2027, .month = 2}, 12, props), (YearMonth{2027, 4}));
}

}  // namespace
}  // namespace demo::ui::detail
