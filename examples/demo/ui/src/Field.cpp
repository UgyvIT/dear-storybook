#include "Field.h"

#include <algorithm>
#include <cmath>
#include <string_view>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui::detail {

void FieldLabel(std::string_view text) {
  if (text.empty()) {
    return;
  }
  const Theme& theme = CurrentTheme();
  const ScopedFont font(theme.fonts.semibold, theme.metrics.type.small);
  // Dear ImGui reads the spacing when the item is laid out, so it applies below this line only.
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, theme.metrics.field.labelGap));
  ImGui::TextUnformatted(text.data(), text.data() + text.size());
  ImGui::PopStyleVar();
}

void FieldLabelLine(std::string_view label, std::string_view reading, float width,
                    ImFont* label_font) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  const ScopedFont font(theme.fonts.regular, m.type.small);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, m.field.labelGap));
  ImGui::Dummy(ImVec2(width, ImGui::GetFontSize()));
  ImGui::PopStyleVar();
  const ImVec2 min = ImGui::GetItemRectMin();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  float reading_width = 0.0F;
  if (!reading.empty()) {
    const FittedText fitted = FitText(reading, width);
    reading_width = fitted.width + m.spacing;
    DrawText(list, ImVec2(min.x + width - fitted.width, min.y), theme.colors.textSecondary, fitted);
  }
  const ScopedFont weight(label_font, m.type.small);
  DrawText(list, min, theme.colors.text, FitText(label, std::max(0.0F, width - reading_width)));
}

float FieldWidth(float logical) {
  if (logical > 0.0F) {
    return std::round(logical * CurrentTheme().options.scale);
  }
  return std::max(ImGui::GetContentRegionAvail().x, 1.0F);
}

void DrawFieldBox(ImDrawList& list, ImVec2 min, ImVec2 max, const FieldLook& look) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  ImU32 border = c.borderStrong;
  if (look.invalid) {
    border = c.ForTone(Tone::Danger).indicator;
  } else if (look.active) {
    border = c.accent.focusRing;
  } else if (look.hovered) {
    border = c.textMuted;
  }
  DrawBox(list, min, max,
          {.fill = c.sunken,
           .border = border,
           .borderWidth = theme.metrics.borderWidth,
           .rounding = theme.metrics.ForSize(Size::Medium).rounding});
}

void FieldNoteLine(const FieldNote& note, float width) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const ScopedFont font(theme.fonts.regular, theme.metrics.type.small);
  ImGui::Dummy(ImVec2(width, ImGui::GetFontSize()));
  const ImVec2 min = ImGui::GetItemRectMin();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  float counter_width = 0.0F;
  if (!note.counter.empty()) {
    const FittedText counter = FitText(note.counter, width);
    counter_width = counter.width + theme.metrics.spacing;
    DrawText(list, ImVec2(min.x + width - counter.width, min.y), c.textMuted, counter);
  }
  const bool invalid = !note.error.empty();
  const FittedText text =
      FitText(invalid ? note.error : note.helper, std::max(0.0F, width - counter_width));
  DrawText(list, min, invalid ? c.ForTone(Tone::Danger).text : c.textSecondary, text);
  if (text.truncated && ImGui::BeginItemTooltip()) {
    const std::string_view full = invalid ? note.error : note.helper;
    ImGui::TextUnformatted(full.data(), full.data() + full.size());
    ImGui::EndTooltip();
  }
}

}  // namespace demo::ui::detail
