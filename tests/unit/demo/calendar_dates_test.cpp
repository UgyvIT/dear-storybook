#include <gtest/gtest.h>

#include "CalendarDates.h"
#include "demo/ui/Calendar.h"

namespace demo::ui::detail {
namespace {

constexpr Date Day(int year, int month, int day) {
  return {.year = year, .month = month, .day = day};
}

TEST(CalendarDates, StartsTheGridOnTheFirstDayOfTheWeek) {
  // 1 December 2026 is a Tuesday.
  EXPECT_EQ(GridDay({.year = 2026, .month = 12}, WeekStart::Monday, 0), Day(2026, 11, 30));
  EXPECT_EQ(GridDay({.year = 2026, .month = 12}, WeekStart::Monday, 1), Day(2026, 12, 1));
  EXPECT_EQ(GridDay({.year = 2026, .month = 12}, WeekStart::Sunday, 0), Day(2026, 11, 29));
  EXPECT_EQ(GridDay({.year = 2026, .month = 12}, WeekStart::Monday, kGridDays - 1),
            Day(2027, 1, 10));
}

TEST(CalendarDates, StepsAcrossYears) {
  EXPECT_EQ(Step({.year = 2026, .month = 12}, 1), (YearMonth{.year = 2027, .month = 1}));
  EXPECT_EQ(Step({.year = 2027, .month = 1}, -1), (YearMonth{.year = 2026, .month = 12}));
  EXPECT_EQ(Step({.year = 2026, .month = 3}, -14), (YearMonth{.year = 2025, .month = 1}));
  EXPECT_EQ(Step({.year = 1, .month = 1}, -1), (YearMonth{.year = 1, .month = 1}));
  EXPECT_EQ(Step({.year = 9999, .month = 12}, 1), (YearMonth{.year = 9999, .month = 12}));
}

TEST(CalendarDates, NumbersWeeksAsIso8601Does) {
  EXPECT_EQ(IsoWeek(Day(2026, 1, 1)), 1);     // a Thursday: week 1 of 2026
  EXPECT_EQ(IsoWeek(Day(2026, 12, 31)), 53);  // 2026 starts on a Thursday: 53 weeks
  EXPECT_EQ(IsoWeek(Day(2027, 1, 3)), 53);    // a Sunday, still in 2026's last week
  EXPECT_EQ(IsoWeek(Day(2027, 1, 4)), 1);
  EXPECT_EQ(IsoWeek(Day(2024, 12, 30)), 1);  // a Monday in week 1 of 2025
  EXPECT_EQ(IsoWeek(Day(2021, 1, 3)), 53);   // a Sunday in week 53 of 2020
}

TEST(CalendarDates, KnowsWhichDaysExist) {
  EXPECT_TRUE(IsValid(Day(2028, 2, 29)));
  EXPECT_FALSE(IsValid(Day(2027, 2, 29)));
  EXPECT_FALSE(IsValid(Day(2026, 12, 0)));
  EXPECT_FALSE(IsValid(Day(2026, 13, 1)));
  EXPECT_FALSE(IsValid(Date{}));
}

TEST(CalendarDates, NamesWeekdaysAndMonths) {
  EXPECT_TRUE(IsWeekend(Day(2026, 12, 5)));
  EXPECT_TRUE(IsWeekend(Day(2026, 12, 6)));
  EXPECT_FALSE(IsWeekend(Day(2026, 12, 7)));
  EXPECT_EQ(WeekdayName(WeekStart::Monday, 0), "Mo");
  EXPECT_EQ(WeekdayName(WeekStart::Monday, 6), "Su");
  EXPECT_EQ(WeekdayName(WeekStart::Sunday, 0), "Su");
  EXPECT_EQ(MonthName(1), "January");
  EXPECT_EQ(MonthName(12), "December");
}

}  // namespace
}  // namespace demo::ui::detail
