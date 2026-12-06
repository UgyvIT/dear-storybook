#include "CalendarCell.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

#include "demo/ui/Theme.h"

namespace demo::ui::detail {
namespace {

// The band of a range, behind the day.
void DrawBand(ImDrawList& list, ImVec2 min, float side, const DayLook& look) {
  if (look.bandTo <= look.bandFrom) {
    return;
  }
  const float inset = CurrentTheme().metrics.borderWidth;
  list.AddRectFilled(ImVec2(std::round(min.x + (side * look.bandFrom)), min.y + inset),
                     ImVec2(std::round(min.x + (side * look.bandTo)), min.y + side - inset),
                     Faded(CurrentTheme().colors.subtleActive));
}

// The accent of a picked day, deeper under the mouse and deeper still while pressed.
ImU32 EndpointFill(const DayLook& look) {
  const AccentColors& accent = CurrentTheme().colors.accent;
  if (look.held) {
    return accent.fillActive;
  }
  return look.hovered ? accent.fillHovered : accent.fill;
}

// The fill or outline that says what the day is: picked, today, or under the mouse. DrawBox
// fades its colours itself.
void DrawMark(ImDrawList& list, ImVec2 min, float side, const DayLook& look) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const ImVec2 max(min.x + side, min.y + side);
  const float rounding = theme.metrics.ForSize(look.size).rounding;
  if (look.endpoint) {
    DrawBox(list, min, max, {.fill = EndpointFill(look), .rounding = rounding});
    return;
  }
  if (look.hovered) {
    DrawBox(list, min, max,
            {.fill = look.held ? c.subtleActive : c.subtleHovered, .rounding = rounding});
  }
  if (look.today) {
    DrawBox(
        list, min, max,
        {.border = c.borderStrong, .borderWidth = theme.metrics.borderWidth, .rounding = rounding});
  }
}

ImU32 NumberColor(const DayLook& look) {
  const Palette& c = CurrentTheme().colors;
  if (look.endpoint) {
    return c.accent.onFill;
  }
  return look.outside || look.disabled ? c.textMuted : c.text;
}

}  // namespace

void DrawDay(ImDrawList& list, ImVec2 min, float side, const DayLook& look) {
  const Theme& theme = CurrentTheme();
  DrawBand(list, min, side, look);
  DrawMark(list, min, side, look);
  const ImU32 color = NumberColor(look);
  const bool strong = look.endpoint || look.today;
  const ScopedFont font(strong ? theme.fonts.semibold : theme.fonts.regular,
                        theme.metrics.ForSize(look.size).fontSize);
  const std::string number = std::format("{}", look.day);
  DrawCentred(list, min, ImVec2(side, side), color, number);
  const float centre_x = min.x + (side * 0.5F);
  if (look.disabled) {
    // Struck through, so that the dimming is not the only sign.
    const float width = ImGui::CalcTextSize(number.c_str()).x + theme.metrics.borderWidth * 2.0F;
    const float y = std::round(min.y + (side * 0.5F)) + 0.5F;
    list.AddLine(ImVec2(std::round(centre_x - (width * 0.5F)), y),
                 ImVec2(std::round(centre_x + (width * 0.5F)), y), Faded(color),
                 theme.metrics.borderWidth);
  }
  if (look.marked) {
    const float radius = std::max(1.0F, std::round(theme.metrics.badge.dotSize * 0.4F));
    list.AddCircleFilled(
        ImVec2(centre_x, min.y + side - (radius * 2.5F)), radius,
        Faded(look.endpoint ? theme.colors.accent.onFill : theme.colors.accent.text));
  }
}

void DrawArrowButton(ImDrawList& list, ImVec2 min, float side, ChevronDirection direction,
                     bool hovered, bool held) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  if (hovered) {
    DrawBox(list, min, ImVec2(min.x + side, min.y + side),
            {.fill = held ? c.subtleActive : c.subtleHovered,
             .rounding = theme.metrics.ForSize(Size::Small).rounding});
  }
  DrawChevron(list, ImVec2(min.x + (side * 0.5F), min.y + (side * 0.5F)), std::round(side * 0.3F),
              hovered ? c.text : c.textSecondary, direction);
}

void DrawHeader(ImDrawList& list, const Grid& grid, YearMonth shown, const ArrowState& previous,
                const ArrowState& next, Size size) {
  const Theme& theme = CurrentTheme();
  ImGui::BeginDisabled(!previous.enabled);  // dims the arrow as it dimmed the item
  DrawArrowButton(list, grid.At(0, 0), grid.side, ChevronDirection::Left, previous.hovered,
                  previous.held);
  ImGui::EndDisabled();
  ImGui::BeginDisabled(!next.enabled);
  DrawArrowButton(list, grid.NextArrow(), grid.side, ChevronDirection::Right, next.hovered,
                  next.held);
  ImGui::EndDisabled();
  const ScopedFont font(theme.fonts.semibold, theme.metrics.ForSize(size).fontSize);
  const std::string title = std::format("{} {}", MonthName(shown.month), shown.year);
  DrawCentred(list, grid.origin, ImVec2(grid.Width(), grid.side), theme.colors.text, title);
}

void DrawLabels(ImDrawList& list, const Grid& grid, const CalendarProps& props, YearMonth shown) {
  const Theme& theme = CurrentTheme();
  const ScopedFont font(theme.fonts.regular, theme.metrics.type.caption);
  const ImVec2 cell(grid.side, grid.side);
  for (int column = 0; column < kWeekDays; ++column) {
    DrawCentred(list, grid.At(grid.lead + column, 1), cell, theme.colors.textSecondary,
                WeekdayName(props.weekStart, column));
  }
  if (grid.lead == 0) {
    return;
  }
  DrawCentred(list, grid.At(0, 1), cell, theme.colors.textMuted, "Wk");
  // A row's ISO week is its Monday's: the first column, or the second when Sunday leads.
  const int monday = props.weekStart == WeekStart::Sunday ? 1 : 0;
  for (int row = 0; row < kGridDays / kWeekDays; ++row) {
    const Date day = GridDay(shown, props.weekStart, (row * kWeekDays) + monday);
    const std::string week = IsValid(day) ? std::format("{}", IsoWeek(day)) : "";
    DrawCentred(list, grid.At(0, kFirstWeekRow + row), cell, theme.colors.textMuted, week);
  }
}

void DrawCentred(ImDrawList& list, ImVec2 min, ImVec2 size, ImU32 color, std::string_view text) {
  const float width = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
  DrawText(list,
           ImVec2(std::round(min.x + ((size.x - width) * 0.5F)), CentredTextTop(min.y, size.y)),
           color, {.shown = text, .truncated = false, .width = width});
}

}  // namespace demo::ui::detail
