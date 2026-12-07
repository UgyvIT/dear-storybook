#include "Toggle.h"

#include <algorithm>
#include <cmath>
#include <string_view>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui::detail {
namespace {

// The size of one line of text in a font.
struct TextExtent {
  float width = 0.0F;
  float height = 0.0F;
};

TextExtent Measure(std::string_view text, ImFont* font, float size) {
  const ScopedFont scoped(font, size);
  return {.width = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x,
          .height = ImGui::GetFontSize()};
}

void DrawLine(ImDrawList& list, ImVec2 position, std::string_view text, ImFont* font, float size,
              ImU32 color) {
  const ScopedFont scoped(font, size);
  const float width = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
  DrawText(list, position, color, {.shown = text, .truncated = false, .width = width});
}

}  // namespace

ToggleRow ToggleItem(const char* id, ImVec2 control_size, const ToggleText& text) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  ImFont* font = theme.fonts.regular;
  const TextExtent label = Measure(text.label, font, text.fontSize);
  const TextExtent description =
      text.description.empty() ? TextExtent{} : Measure(text.description, font, m.type.small);

  // The first line is at least as tall as a small control, so a column of toggles keeps the
  // density's rhythm; the description hangs under the label.
  const float line = std::max({m.ForSize(Size::Small).height, control_size.y, label.height});
  const float label_offset = std::floor((line - label.height) * 0.5F);
  const float height =
      text.description.empty() ? line : (2.0F * label_offset) + label.height + description.height;
  const bool has_text = !text.label.empty() || !text.description.empty();
  const float gap = has_text ? m.toggle.gap : 0.0F;
  const float width = control_size.x + gap + std::max(label.width, description.width);

  ToggleRow row;
  row.clicked = ImGui::InvisibleButton(id, ImVec2(width, height), ImGuiButtonFlags_EnableNav);
  row.hovered = ImGui::IsItemHovered();
  row.held = ImGui::IsItemActive();
  const ImVec2 min = ImGui::GetItemRectMin();
  row.controlMin = ImVec2(min.x, min.y + std::floor((line - control_size.y) * 0.5F));

  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 text_min(min.x + control_size.x + gap, min.y + label_offset);
  DrawLine(list, text_min, text.label, font, text.fontSize, theme.colors.text);
  if (!text.description.empty()) {
    DrawLine(list, ImVec2(text_min.x, text_min.y + label.height), text.description, font,
             m.type.small, theme.colors.textSecondary);
  }
  if (row.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  return row;
}

}  // namespace demo::ui::detail
