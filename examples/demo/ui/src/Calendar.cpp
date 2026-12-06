#include "demo/ui/Calendar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>

#include <imgui.h>

#include "CalendarCell.h"
#include "CalendarDates.h"
#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using detail::kGridDays;
using detail::kWeekDays;
using detail::YearMonth;

// Rows of the calendar, each one day tall: the header, the weekday names and six weeks.
constexpr int kRows = 8;
constexpr int kFirstWeekRow = 2;

// Where the parts go: square cells, a gap under the header, and a column of week numbers
// before the days when they are shown.
struct Grid {
  ImVec2 origin{};
  float side = 0.0F;
  float gap = 0.0F;
  int lead = 0;  // 1 with week numbers

  [[nodiscard]] float Width() const { return side * static_cast<float>(kWeekDays + lead); }
  [[nodiscard]] float Height() const { return (side * static_cast<float>(kRows)) + gap; }
  // The top-left corner of the cell in `column` (0 for the week numbers, when shown) of `row`.
  [[nodiscard]] ImVec2 At(int column, int row) const {
    return {origin.x + (side * static_cast<float>(column)),
            origin.y + (side * static_cast<float>(row)) + (row > 0 ? gap : 0.0F)};
  }
  [[nodiscard]] ImVec2 Day(int cell) const {
    return At(lead + (cell % kWeekDays), kFirstWeekRow + (cell / kWeekDays));
  }
};

// One cell of the month grid, as the item pass found it.
struct DayItem {
  Date date{};
  bool shown = false;  // false for a neighbouring month's day when they are hidden
  bool outside = false;
  bool enabled = false;
  bool hovered = false;
  bool held = false;
  bool clicked = false;
};

using Days = std::array<DayItem, kGridDays>;

// An arrow button, as the item pass found it.
struct Arrow {
  bool hovered = false;
  bool held = false;
  bool clicked = false;
};

std::string LongDate(const Date& date) {
  return std::format("{} {} {}", date.day, detail::MonthName(date.month), date.year);
}

// Why `day` cannot be picked; empty when it can.
std::string Unavailable(const Date& day, const CalendarProps& props) {
  if (!detail::IsValid(day)) {
    return "Outside the calendar";
  }
  if (detail::IsValid(props.earliest) && day < props.earliest) {
    return std::format("Available from {}", LongDate(props.earliest));
  }
  if (detail::IsValid(props.latest) && props.latest < day) {
    return std::format("Available until {}", LongDate(props.latest));
  }
  if (props.disableWeekends && detail::IsWeekend(day)) {
    return "Weekends are not available";
  }
  return {};
}

Arrow SubmitArrow(const char* id, ImVec2 min, float side, const char* tooltip) {
  ImGui::SetCursorScreenPos(min);
  Arrow arrow;
  arrow.clicked = ImGui::InvisibleButton(id, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
  arrow.hovered = ImGui::IsItemHovered();
  arrow.held = ImGui::IsItemActive();
  if (arrow.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ImGui::SetItemTooltip("%s", tooltip);
  }
  return arrow;
}

// The item of one day: it takes the mouse and keyboard focus; drawing comes later.
void SubmitDay(const Grid& grid, const CalendarProps& props, int cell, DayItem& item) {
  const std::string why = Unavailable(item.date, props);
  item.enabled = why.empty();
  ImGui::PushID(cell);
  ImGui::BeginDisabled(!item.enabled);
  ImGui::SetCursorScreenPos(grid.Day(cell));
  item.clicked =
      ImGui::InvisibleButton("##day", ImVec2(grid.side, grid.side), ImGuiButtonFlags_EnableNav);
  item.hovered = ImGui::IsItemHovered();
  item.held = ImGui::IsItemActive();
  if (item.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  if (!item.enabled) {
    ImGui::SetItemTooltip("%s", why.c_str());  // the tooltip flags allow a disabled item
  }
  ImGui::EndDisabled();
  ImGui::PopID();
}

Days SubmitDays(const Grid& grid, const CalendarProps& props, YearMonth shown) {
  Days days{};
  for (int cell = 0; cell < kGridDays; ++cell) {
    DayItem& item = days[static_cast<std::size_t>(cell)];
    item.date = detail::GridDay(shown, props.weekStart, cell);
    item.outside = item.date.year != shown.year || item.date.month != shown.month;
    item.shown = !item.outside || props.outsideDays;
    if (item.shown) {
      SubmitDay(grid, props, cell, item);
    }
  }
  return days;
}

// The days a range's band spans: the selection, or while its last day is still to be picked,
// the days from its first day to the one under the mouse. first == last draws no band.
struct Span {
  Date first{};
  Date last{};
};

Span BandSpan(const CalendarProps& props, const Date& hovered) {
  if (props.mode != CalendarMode::Range || !detail::IsValid(props.selected)) {
    return {};
  }
  const Date end = detail::IsValid(props.rangeEnd) ? props.rangeEnd : hovered;
  if (!detail::IsValid(end)) {
    return {};
  }
  return {.first = std::min(props.selected, end), .last = std::max(props.selected, end)};
}

detail::DayLook LookOf(const DayItem& item, const CalendarProps& props, const Span& band) {
  const Date& day = item.date;
  const bool range = props.mode == CalendarMode::Range;
  detail::DayLook look{.day = day.day,
                       .size = props.size,
                       .endpoint = day == props.selected || (range && day == props.rangeEnd),
                       .today = day == props.today,
                       .hovered = item.hovered,
                       .held = item.held,
                       .outside = item.outside,
                       .disabled = !item.enabled,
                       .marked = std::ranges::find(props.marked, day) != props.marked.end()};
  if (band.first < band.last && band.first <= day && day <= band.last) {
    look.bandFrom = day == band.first ? 0.5F : 0.0F;
    look.bandTo = day == band.last ? 0.5F : 1.0F;
  }
  return look;
}

void DrawHeader(ImDrawList& list, const Grid& grid, YearMonth shown, const Arrow& previous,
                const Arrow& next, Size size) {
  const Theme& theme = CurrentTheme();
  detail::DrawArrowButton(list, grid.At(0, 0), grid.side, detail::ChevronDirection::Left,
                          previous.hovered, previous.held);
  detail::DrawArrowButton(list, ImVec2(grid.origin.x + grid.Width() - grid.side, grid.origin.y),
                          grid.side, detail::ChevronDirection::Right, next.hovered, next.held);
  const detail::ScopedFont font(theme.fonts.semibold, theme.metrics.ForSize(size).fontSize);
  const std::string title = std::format("{} {}", detail::MonthName(shown.month), shown.year);
  detail::DrawCentred(list, grid.origin, ImVec2(grid.Width(), grid.side), theme.colors.text, title);
}

// The weekday names over the columns, and the week numbers before the rows.
void DrawLabels(ImDrawList& list, const Grid& grid, const CalendarProps& props, YearMonth shown) {
  const Theme& theme = CurrentTheme();
  const detail::ScopedFont font(theme.fonts.regular, theme.metrics.type.caption);
  const ImVec2 cell(grid.side, grid.side);
  for (int column = 0; column < kWeekDays; ++column) {
    detail::DrawCentred(list, grid.At(grid.lead + column, 1), cell, theme.colors.textSecondary,
                        detail::WeekdayName(props.weekStart, column));
  }
  if (grid.lead == 0) {
    return;
  }
  detail::DrawCentred(list, grid.At(0, 1), cell, theme.colors.textMuted, "Wk");
  // A row's ISO week is its Monday's: the first column, or the second when Sunday leads.
  const int monday = props.weekStart == WeekStart::Sunday ? 1 : 0;
  for (int row = 0; row < kGridDays / kWeekDays; ++row) {
    const Date day = detail::GridDay(shown, props.weekStart, (row * kWeekDays) + monday);
    const std::string week = detail::IsValid(day) ? std::format("{}", detail::IsoWeek(day)) : "";
    detail::DrawCentred(list, grid.At(0, kFirstWeekRow + row), cell, theme.colors.textMuted, week);
  }
}

void DrawDays(ImDrawList& list, const Grid& grid, const CalendarProps& props, const Days& days,
              const Date& hovered) {
  const Span band = BandSpan(props, hovered);
  for (int cell = 0; cell < kGridDays; ++cell) {
    const DayItem& item = days[static_cast<std::size_t>(cell)];
    if (!item.shown) {
      continue;
    }
    ImGui::BeginDisabled(!item.enabled);  // dims the drawing as it dimmed the item
    detail::DrawDay(list, grid.Day(cell), grid.side, LookOf(item, props, band));
    ImGui::EndDisabled();
  }
}

// A click on `day`: a new selection, or in Range mode the other end of the started range.
void Pick(const CalendarProps& props, const Date& day, CalendarResult& result) {
  result.picked = true;
  const bool starts = props.mode == CalendarMode::Single || !detail::IsValid(props.selected)
                      || detail::IsValid(props.rangeEnd);
  if (starts) {
    result.selected = day;
    result.rangeEnd = {};
    return;
  }
  result.selected = std::min(props.selected, day);
  result.rangeEnd = std::max(props.selected, day);
}

void ShowMonth(YearMonth month, CalendarResult& result) {
  result.moved = true;
  result.year = month.year;
  result.month = month.month;
}

}  // namespace

CalendarResult Calendar(const char* id, const CalendarProps& props) {
  const Theme& theme = CurrentTheme();
  const YearMonth shown = detail::Clamped({.year = props.year, .month = props.month});
  const Grid grid{.origin = ImGui::GetCursorScreenPos(),
                  .side = theme.metrics.ForSize(props.size).height,
                  .gap = std::round(theme.metrics.spacing * 0.5F),
                  .lead = props.weekNumbers ? 1 : 0};
  CalendarResult result{.selected = props.selected,
                        .rangeEnd = props.rangeEnd,
                        .year = shown.year,
                        .month = shown.month};
  ImGui::PushID(id);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  // The items first, on the upper channel: the focus ring ImGui draws with them stays on top of
  // the days, which are drawn once it is known which one is under the mouse.
  ImDrawListSplitter splitter;
  splitter.Split(&list, 2);
  splitter.SetCurrentChannel(&list, 1);
  const Arrow previous = SubmitArrow("##previous", grid.At(0, 0), grid.side, "Previous month");
  const Arrow next =
      SubmitArrow("##next", ImVec2(grid.origin.x + grid.Width() - grid.side, grid.origin.y),
                  grid.side, "Next month");
  const Days days = SubmitDays(grid, props, shown);
  const auto under_mouse = std::ranges::find_if(days, [](const DayItem& d) { return d.hovered; });
  result.hovered = under_mouse != days.end() ? under_mouse->date : Date{};

  splitter.SetCurrentChannel(&list, 0);
  DrawHeader(list, grid, shown, previous, next, props.size);
  DrawLabels(list, grid, props, shown);
  DrawDays(list, grid, props, days, result.hovered);
  splitter.Merge(&list);

  if (previous.clicked || next.clicked) {
    ShowMonth(detail::Step(shown, previous.clicked ? -1 : 1), result);
  }
  const auto clicked = std::ranges::find_if(days, [](const DayItem& d) { return d.clicked; });
  if (clicked != days.end()) {
    Pick(props, clicked->date, result);
    if (clicked->outside) {
      ShowMonth({.year = clicked->date.year, .month = clicked->date.month}, result);
    }
  }
  // One item over the whole calendar, so it takes its place in the layout.
  ImGui::SetCursorScreenPos(grid.origin);
  ImGui::Dummy(ImVec2(grid.Width(), grid.Height()));
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
