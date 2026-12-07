#include "demo/ui/Button.h"

#include <algorithm>
#include <cmath>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

enum class Interaction { Idle, Hovered, Pressed };

// The colours of one variant in one interaction state; zero alpha draws nothing.
struct ButtonColors {
  ImU32 fill = 0;
  ImU32 border = 0;
  ImU32 content = 0;
};

ImU32 ByState(Interaction state, ImU32 idle, ImU32 hovered, ImU32 pressed) {
  switch (state) {
    case Interaction::Hovered:
      return hovered;
    case Interaction::Pressed:
      return pressed;
    case Interaction::Idle:
      break;
  }
  return idle;
}

ButtonColors ColorsFor(ButtonVariant variant, Interaction state, const Palette& c) {
  switch (variant) {
    case ButtonVariant::Secondary:
      return {.fill = ByState(state, c.control, c.controlHovered, c.controlActive),
              .border = c.borderStrong,
              .content = c.text};
    case ButtonVariant::Ghost:
      return {.fill = ByState(state, 0, c.subtleHovered, c.subtleActive),
              .border = 0,
              .content = c.accent.text};
    case ButtonVariant::Danger: {
      const ToneColors& danger = c.ForTone(Tone::Danger);
      return {.fill = ByState(state, danger.solid, danger.solidHovered, danger.solidActive),
              .border = 0,
              .content = danger.onSolid};
    }
    case ButtonVariant::Primary:
      break;
  }
  return {.fill = ByState(state, c.accent.fill, c.accent.fillHovered, c.accent.fillActive),
          .border = 0,
          .content = c.accent.onFill};
}

// A loading button looks idle: it ignores the mouse until the work is done.
Interaction InteractionOf(bool hovered, bool held, bool loading) {
  if (loading || !hovered) {
    return Interaction::Idle;
  }
  return held ? Interaction::Pressed : Interaction::Hovered;
}

// What sits inside the button, measured in its font: an icon or spinner, then the label.
struct Content {
  float glyphWidth = 0.0F;
  float gap = 0.0F;
  float labelWidth = 0.0F;

  [[nodiscard]] float Width() const { return glyphWidth + gap + labelWidth; }
};

Content Measure(const ButtonProps& props, const ControlMetrics& metrics) {
  Content content;
  if (props.loading) {
    content.glyphWidth = ImGui::GetFontSize();
  } else if (!props.icon.empty()) {
    content.glyphWidth =
        ImGui::CalcTextSize(props.icon.data(), props.icon.data() + props.icon.size()).x;
  }
  if (!props.label.empty()) {
    content.labelWidth =
        ImGui::CalcTextSize(props.label.data(), props.label.data() + props.label.size()).x;
    content.gap = content.glyphWidth > 0.0F ? metrics.gap : 0.0F;
  }
  return content;
}

// Draws the content centred in [min, max]; returns whether the label had to be shortened.
bool DrawContent(const ButtonProps& props, const Content& content, ImVec2 min, ImVec2 max,
                 ImU32 color) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& metrics = theme.metrics.ForSize(props.size);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float room = (max.x - min.x) - (2.0F * metrics.paddingX);
  const detail::FittedText label =
      detail::FitText(props.label, std::max(0.0F, room - content.glyphWidth - content.gap));
  const float width = content.glyphWidth + content.gap + label.width;
  const float left = std::floor(min.x + (((max.x - min.x) - width) * 0.5F));
  const float top = detail::CentredTextTop(min.y, max.y - min.y);
  if (props.loading) {
    const float radius = content.glyphWidth * 0.4F;
    const ImVec2 centre(left + (content.glyphWidth * 0.5F), (min.y + max.y) * 0.5F);
    detail::DrawSpinner(list, centre, radius, color, theme.options.reducedMotion);
  } else if (!props.icon.empty()) {
    detail::DrawText(list, ImVec2(left, top), color,
                     {.shown = props.icon, .width = content.glyphWidth});
  }
  detail::DrawText(list, ImVec2(left + content.glyphWidth + content.gap, top), color, label);
  return label.truncated;
}

}  // namespace

float ButtonWidth(const ButtonProps& props) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& metrics = theme.metrics.ForSize(props.size);
  const detail::ScopedFont font(theme.fonts.semibold, metrics.fontSize);
  return props.label.empty() ? metrics.height
                             : Measure(props, metrics).Width() + (2.0F * metrics.paddingX);
}

ButtonResult Button(const char* id, const ButtonProps& props) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& metrics = theme.metrics.ForSize(props.size);
  ImGui::BeginDisabled(props.disabled);
  bool clicked = false;
  bool hovered = false;
  bool truncated = false;
  {
    const detail::ScopedFont font(theme.fonts.semibold, metrics.fontSize);
    const Content content = Measure(props, metrics);
    // Without a label, the button is a square around its icon.
    const float natural =
        props.label.empty() ? metrics.height : content.Width() + (2.0F * metrics.paddingX);
    const float width =
        props.fullWidth ? std::max(ImGui::GetContentRegionAvail().x, metrics.height) : natural;
    clicked = ImGui::InvisibleButton(id, ImVec2(width, metrics.height), ImGuiButtonFlags_EnableNav);
    hovered = ImGui::IsItemHovered();
    const Interaction state = InteractionOf(hovered, ImGui::IsItemActive(), props.loading);
    const ButtonColors colors = ColorsFor(props.variant, state, theme.colors);
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    detail::DrawBox(*ImGui::GetWindowDrawList(), min, max,
                    {.fill = colors.fill,
                     .border = colors.border,
                     .borderWidth = theme.metrics.borderWidth,
                     .rounding = metrics.rounding});
    truncated = DrawContent(props, content, min, max, colors.content);
  }
  if (truncated && ImGui::BeginItemTooltip()) {
    ImGui::TextUnformatted(props.label.data(), props.label.data() + props.label.size());
    ImGui::EndTooltip();
  }
  if (hovered && !props.loading) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  ImGui::EndDisabled();
  return {.clicked = clicked && !props.loading, .hovered = hovered};
}

}  // namespace demo::ui
