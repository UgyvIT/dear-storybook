#include "demo/ui/Calendar.h"

#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

ImGuiKeyChord Shifted(ImGuiKey key) {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Shift)
                                    | static_cast<unsigned>(key));
}

constexpr Date Day(int year, int month, int day) {
  return {.year = year, .month = month, .day = day};
}

// December 2026, which starts on a Tuesday: in a Monday-first grid the 1st is in column 1.
class CalendarTest : public ::testing::Test {
 protected:
  CalendarTest() : harness_([this] { Draw(); }, {}, {.width = 400.0F, .height = 400.0F}) {}

  void Draw() {
    last_ = Calendar("##calendar", props_);
    if (last_.picked) {
      props_.selected = last_.selected;
      props_.rangeEnd = last_.rangeEnd;
      ++picks_;
    }
    if (last_.moved && follows_moves_) {
      props_.year = last_.year;
      props_.month = last_.month;
    }
  }

  [[nodiscard]] float Side() const { return CurrentTheme().metrics.ForSize(props_.size).height; }
  [[nodiscard]] static float Gap() { return std::round(CurrentTheme().metrics.spacing * 0.5F); }

  // The centre of grid cell `cell` (0 to 41, row by row), as the calendar was last laid out.
  [[nodiscard]] ImVec2 CellCentre(int cell) const {
    const ImVec2 origin = harness_.LastItem().min;
    const int column = (props_.weekNumbers ? 1 : 0) + (cell % 7);
    const int row = 2 + (cell / 7);  // under the header and the weekday names
    return {origin.x + (Side() * (static_cast<float>(column) + 0.5F)),
            origin.y + Gap() + (Side() * (static_cast<float>(row) + 0.5F))};
  }
  // The centre of December `day`, 2026.
  [[nodiscard]] ImVec2 December(int day) const { return CellCentre(day); }

  // Gives December `day`, 2026, the keyboard focus: past the arrows onto 30 November, then
  // across and down the grid.
  void FocusDecember(int day) {
    harness_.Input().Tab(3);
    for (int row = 0; row < day / 7; ++row) {
      harness_.Input().Press(ImGuiKey_DownArrow);
    }
    for (int column = 0; column < day % 7; ++column) {
      harness_.Input().Press(ImGuiKey_RightArrow);
    }
  }

  // The centre of the arrow to the next month (`forward`) or the previous one.
  [[nodiscard]] ImVec2 Arrow(bool forward) const {
    const dsb::testing::ItemRect rect = harness_.LastItem();
    const float x = forward ? rect.max.x - (Side() * 0.5F) : rect.min.x + (Side() * 0.5F);
    return {x, rect.min.y + (Side() * 0.5F)};
  }

  CalendarProps props_;
  CalendarResult last_;
  bool follows_moves_ = true;  // shows the month the calendar moved to, as a caller should
  int picks_ = 0;
  ComponentHarness harness_;
};

TEST_F(CalendarTest, HasSixWeeksUnderTheHeaderAndTheWeekdays) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), (8.0F * Side()) + Gap());
  EXPECT_EQ(Width(harness_.LastItem()), 7.0F * Side());
  props_.weekNumbers = true;
  harness_.Input().Frames(1);
  EXPECT_EQ(Width(harness_.LastItem()), 8.0F * Side());
}

TEST_F(CalendarTest, PicksAClickedDay) {
  harness_.Input().Frames(2);
  harness_.Input().Click(December(18));
  EXPECT_EQ(picks_, 1);
  EXPECT_EQ(props_.selected, Day(2026, 12, 18));
  EXPECT_EQ(props_.rangeEnd, Date{});
}

TEST_F(CalendarTest, TakesARangeInTwoClicksInEitherOrder) {
  props_.mode = CalendarMode::Range;
  harness_.Input().Frames(2);
  harness_.Input().Click(December(19));
  harness_.Input().Click(December(8));
  EXPECT_EQ(props_.selected, Day(2026, 12, 8));
  EXPECT_EQ(props_.rangeEnd, Day(2026, 12, 19));
  harness_.Input().Click(December(24));  // a third click starts a new range
  EXPECT_EQ(props_.selected, Day(2026, 12, 24));
  EXPECT_EQ(props_.rangeEnd, Date{});
}

TEST_F(CalendarTest, IgnoresDaysThatCannotBePicked) {
  props_.disableWeekends = true;
  props_.earliest = Day(2026, 12, 7);
  props_.latest = Day(2026, 12, 23);
  harness_.Input().Frames(2);
  harness_.Input().Click(December(5));   // a Saturday
  harness_.Input().Click(December(4));   // before the earliest day
  harness_.Input().Click(December(28));  // after the latest
  EXPECT_EQ(picks_, 0);
  harness_.Input().Click(December(7));
  EXPECT_EQ(props_.selected, Day(2026, 12, 7));
}

TEST_F(CalendarTest, ArrowsMoveAcrossTheYear) {
  harness_.Input().Frames(2);
  harness_.Input().Click(Arrow(true));
  EXPECT_EQ(props_.year, 2027);
  EXPECT_EQ(props_.month, 1);
  harness_.Input().Click(Arrow(false));
  harness_.Input().Click(Arrow(false));
  EXPECT_EQ(props_.year, 2026);
  EXPECT_EQ(props_.month, 11);
  EXPECT_EQ(picks_, 0);
}

TEST_F(CalendarTest, PickingADayOfTheNeighbouringMonthShowsThatMonth) {
  harness_.Input().Frames(2);
  harness_.Input().Click(CellCentre(0));  // 30 November
  EXPECT_EQ(props_.selected, Day(2026, 11, 30));
  EXPECT_EQ(props_.month, 11);
}

TEST_F(CalendarTest, HidesTheNeighbouringMonthsWhenAsked) {
  props_.outsideDays = false;
  harness_.Input().Frames(2);
  harness_.Input().Click(CellCentre(0));
  EXPECT_EQ(picks_, 0);
  EXPECT_EQ(props_.month, 12);
}

TEST_F(CalendarTest, ReportsTheDayUnderTheMouse) {
  harness_.Input().Frames(2);
  harness_.Input().MoveMouse(December(9));
  EXPECT_EQ(last_.hovered, Day(2026, 12, 9));
}

TEST_F(CalendarTest, MovesBetweenDaysAndPicksFromTheKeyboard) {
  harness_.Input().Frames(2);
  harness_.Input().Tab(3);  // past the two arrows, onto the first cell: 30 November
  harness_.Input().Press(ImGuiKey_RightArrow);
  harness_.Input().Press(ImGuiKey_DownArrow);
  EXPECT_EQ(picks_, 0);
  harness_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(picks_, 1);
  EXPECT_EQ(props_.selected, Day(2026, 12, 8));
}

TEST_F(CalendarTest, ArrowsStopAtTheLimits) {
  props_.earliest = Day(2026, 12, 7);
  props_.latest = Day(2027, 1, 15);
  harness_.Input().Frames(2);
  harness_.Input().Click(Arrow(false));  // no day before 7 December
  EXPECT_EQ(props_.month, 12);
  harness_.Input().Click(Arrow(true));
  harness_.Input().Click(Arrow(true));  // no day after 15 January
  EXPECT_EQ(props_.year, 2027);
  EXPECT_EQ(props_.month, 1);
}

TEST_F(CalendarTest, PagesMonthsAndYearsFromTheKeyboard) {
  harness_.Input().Frames(2);
  FocusDecember(1);
  harness_.Input().Press(ImGuiKey_PageDown);
  EXPECT_EQ(props_.year, 2027);
  EXPECT_EQ(props_.month, 1);
  harness_.Input().Frames(2);
  const ImVec2 focused = harness_.Input().FocusedRect().Centre();
  EXPECT_EQ(focused.x, CellCentre(4).x);  // 1 January 2027, a Friday
  EXPECT_EQ(focused.y, CellCentre(4).y);
  harness_.Input().Press(Shifted(ImGuiKey_PageUp));
  EXPECT_EQ(props_.year, 2026);
  EXPECT_EQ(props_.month, 1);
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(props_.selected, Day(2026, 1, 1));
}

// A caller that does not show the month paged to leaves the day there unfocused: shown later,
// in another way, it does not take the focus.
TEST_F(CalendarTest, ForgetsAPageTheCallerDidNotFollow) {
  harness_.Input().Frames(2);
  FocusDecember(1);
  follows_moves_ = false;
  harness_.Input().Press(Shifted(ImGuiKey_PageDown));  // to 1 December 2027, not in this grid
  harness_.Input().Frames(2);
  ASSERT_EQ(props_.year, 2026);
  props_.year = 2027;
  harness_.Input().Frames(2);
  EXPECT_NE(harness_.Input().FocusedRect().Centre().x, CellCentre(2).x);  // a Wednesday
}

TEST_F(CalendarTest, PagingKeepsTheDayWithinTheMonth) {
  harness_.Input().Frames(2);
  FocusDecember(31);
  harness_.Input().Press(ImGuiKey_PageDown);
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_PageDown);  // 31 January, then the last day of February
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(props_.selected, Day(2027, 2, 28));
}

// 2 January 2027 is a Saturday: a disabled day takes no focus, so paging onto it left the
// keyboard with nowhere to be. The nearest day that can be picked takes it instead.
TEST_F(CalendarTest, PagingOntoADisabledDayFocusesTheNearestOther) {
  props_.disableWeekends = true;
  harness_.Input().Frames(2);
  FocusDecember(2);
  harness_.Input().Press(ImGuiKey_PageDown);
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(props_.selected, Day(2027, 1, 1));
}

TEST_F(CalendarTest, PagingPastTheLastDayFocusesTheLastDay) {
  props_.latest = Day(2027, 1, 15);
  harness_.Input().Frames(2);
  FocusDecember(30);
  harness_.Input().Press(ImGuiKey_PageDown);
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(props_.selected, Day(2027, 1, 15));
}

TEST_F(CalendarTest, PagingStopsAtTheLimits) {
  props_.latest = Day(2027, 1, 15);
  harness_.Input().Frames(2);
  FocusDecember(1);
  harness_.Input().Press(ImGuiKey_PageDown);
  harness_.Input().Frames(2);
  harness_.Input().Press(ImGuiKey_PageDown);
  harness_.Input().Press(Shifted(ImGuiKey_PageDown));
  EXPECT_EQ(props_.year, 2027);
  EXPECT_EQ(props_.month, 1);
}

TEST_F(CalendarTest, PlacesTheFirstOnTheRightWeekday) {
  props_.weekStart = WeekStart::Sunday;  // the 1st moves one column right
  harness_.Input().Frames(2);
  harness_.Input().Click(CellCentre(2));
  EXPECT_EQ(props_.selected, Day(2026, 12, 1));
}

}  // namespace
}  // namespace demo::ui
