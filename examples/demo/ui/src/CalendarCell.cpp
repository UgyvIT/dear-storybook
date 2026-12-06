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

void DrawCentred(ImDrawList& list, ImVec2 min, ImVec2 size, ImU32 color, std::string_view text) {
  const float width = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
  DrawText(list,
           ImVec2(std::round(min.x + ((size.x - width) * 0.5F)), CentredTextTop(min.y, size.y)),
           color, {.shown = text, .truncated = false, .width = width});
}

}  // namespace demo::ui::detail
