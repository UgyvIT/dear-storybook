#include "demo/ui/Checkbox.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <imgui.h>

#include "Draw.h"
#include "Toggle.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

enum class Mark { None, Check, Dash };

Mark MarkOf(const CheckboxProps& props) {
  if (props.indeterminate) {
    return Mark::Dash;
  }
  return props.checked ? Mark::Check : Mark::None;
}

// An empty box is a well with an outline strong enough to find it (3:1); a marked box is
// filled with the accent, so checked and unchecked differ in more than a hue.
detail::BoxStyle BoxStyleFor(Mark mark, bool hovered, const Theme& theme) {
  const Palette& c = theme.colors;
  const float rounding = theme.metrics.ForSize(Size::Small).rounding;
  if (mark == Mark::None) {
    return {.fill = hovered ? c.subtleHovered : c.sunken,
            .border = hovered ? c.textSecondary : c.textMuted,
            .borderWidth = theme.metrics.borderWidth,
            .rounding = rounding};
  }
  return {.fill = hovered ? c.accent.fillHovered : c.accent.fill,
          .border = 0,
          .borderWidth = 0.0F,
          .rounding = rounding};
}

// The check and the dash are drawn, not taken from a font, so they need no icon font and scale
// with the box.
void DrawMark(ImDrawList& list, ImVec2 min, float size, Mark mark, ImU32 color) {
  const float stroke = std::max(1.5F, std::round(size * 0.125F));
  const auto at = [&](float x, float y) { return ImVec2(min.x + (x * size), min.y + (y * size)); };
  if (mark == Mark::Check) {
    const std::array points{at(0.26F, 0.52F), at(0.43F, 0.69F), at(0.75F, 0.35F)};
    list.AddPolyline(points.data(), static_cast<int>(points.size()), detail::Faded(color), stroke);
  } else if (mark == Mark::Dash) {
    const float top = std::round(min.y + ((size - stroke) * 0.5F));
    list.AddRectFilled(ImVec2(std::round(at(0.27F, 0.0F).x), top),
                       ImVec2(std::round(at(0.73F, 0.0F).x), top + stroke), detail::Faded(color),
                       stroke * 0.5F);
  }
}

}  // namespace

CheckboxResult Checkbox(const char* id, const CheckboxProps& props) {
  const Theme& theme = CurrentTheme();
  const float box = theme.metrics.toggle.box;
  ImGui::BeginDisabled(props.disabled);
  const detail::ToggleRow row = detail::ToggleItem(id, ImVec2(box, box),
                                                   {.label = props.label,
                                                    .description = props.description,
                                                    .fontSize = theme.metrics.type.body});
  const Mark mark = MarkOf(props);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 max(row.controlMin.x + box, row.controlMin.y + box);
  detail::DrawBox(list, row.controlMin, max, BoxStyleFor(mark, row.hovered, theme));
  DrawMark(list, row.controlMin, box, mark, theme.colors.accent.onFill);
  ImGui::EndDisabled();
  // A click checks an indeterminate box, as in most toolkits: "select all" comes first.
  const bool checked = row.clicked ? (props.indeterminate || !props.checked) : props.checked;
  return {.changed = row.clicked, .checked = checked, .hovered = row.hovered};
}

}  // namespace demo::ui
