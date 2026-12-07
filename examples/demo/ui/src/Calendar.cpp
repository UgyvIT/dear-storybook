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
#include "CalendarNav.h"
#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using detail::Grid;
using detail::kGridDays;
using detail::YearMonth;

// One cell of the month grid, as the item pass found it.
struct DayItem {
  Date date{};
  bool shown = false;  // false for a neighbouring month's day when they are hidden
  bool outside = false;
  bool enabled = false;
  bool hovered = false;
  bool held = false;
  bool clicked = false;
  bool focused = false;     // has keyboard focus
  bool wantsFocus = false;  // takes keyboard focus this frame: the keyboard paged to it
};

using Days = std::array<DayItem, kGridDays>;

// The arrow to the previous or the next (`forward`) month; disabled when the limits leave no
// month that way.
detail::ArrowState SubmitArrow(const char* id, ImVec2 min, float side, bool enabled, bool forward) {
  ImGui::SetCursorScreenPos(min);
  detail::ArrowState arrow{.enabled = enabled};
  ImGui::BeginDisabled(!enabled);
  arrow.clicked = ImGui::InvisibleButton(id, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
  arrow.hovered = ImGui::IsItemHovered();
  arrow.held = ImGui::IsItemActive();
  if (arrow.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  if (enabled) {
    ImGui::SetItemTooltip("%s", forward ? "Next month" : "Previous month");
  } else {
    ImGui::SetItemTooltip("%s",
                          forward ? "No later day can be picked" : "No earlier day can be picked");
  }
  ImGui::EndDisabled();
  return arrow;
}

// The item of one day: it takes the mouse and keyboard focus; drawing comes later.
void SubmitDay(const Grid& grid, const CalendarProps& props, int cell, DayItem& item) {
  const std::string why = detail::Unavailable(item.date, props);
  item.enabled = why.empty();
  ImGui::PushID(cell);
  ImGui::BeginDisabled(!item.enabled);
  ImGui::SetCursorScreenPos(grid.Day(cell));
  if (item.wantsFocus) {
    ImGui::SetKeyboardFocusHere();
  }
  item.clicked =
      ImGui::InvisibleButton("##day", ImVec2(grid.side, grid.side), ImGuiButtonFlags_EnableNav);
  item.hovered = ImGui::IsItemHovered();
  item.held = ImGui::IsItemActive();
  item.focused = ImGui::IsItemFocused();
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
      item.wantsFocus = detail::TakeFocus(item.date);
      SubmitDay(grid, props, cell, item);
    }
  }
  detail::ForgetFocusRequest();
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

// PageUp or PageDown while `focused` has keyboard focus: another month, and the same day of it
// (or its last) takes the focus there, or the nearest that can be picked: a disabled day takes
// no focus.
void Page(const CalendarProps& props, YearMonth shown, const Date& focused,
          CalendarResult& result) {
  const YearMonth target = detail::Reachable(shown, detail::PagedMonths(), props);
  if (target == shown) {
    return;
  }
  ShowMonth(target, result);
  const Date same_day{.year = target.year,
                      .month = target.month,
                      .day = std::min(focused.day, detail::DaysIn(target))};
  detail::RequestFocus(detail::NearestAvailable(same_day, props));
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
  const detail::ArrowState previous = SubmitArrow(
      "##previous", grid.At(0, 0), grid.side, detail::Reachable(shown, -1, props) != shown, false);
  const detail::ArrowState next = SubmitArrow("##next", grid.NextArrow(), grid.side,
                                              detail::Reachable(shown, 1, props) != shown, true);
  const Days days = SubmitDays(grid, props, shown);
  const auto under_mouse = std::ranges::find_if(days, [](const DayItem& d) { return d.hovered; });
  result.hovered = under_mouse != days.end() ? under_mouse->date : Date{};

  splitter.SetCurrentChannel(&list, 0);
  detail::DrawHeader(list, grid, shown, previous, next, props.size);
  detail::DrawLabels(list, grid, props, shown);
  DrawDays(list, grid, props, days, result.hovered);
  splitter.Merge(&list);

  if (previous.clicked || next.clicked) {
    ShowMonth(detail::Reachable(shown, previous.clicked ? -1 : 1, props), result);
  }
  const auto focused = std::ranges::find_if(days, [](const DayItem& d) { return d.focused; });
  if (focused != days.end()) {
    Page(props, shown, focused->date, result);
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
