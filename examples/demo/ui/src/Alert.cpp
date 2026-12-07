#include "demo/ui/Alert.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "Draw.h"
#include "ToneIcon.h"
#include "demo/ui/Button.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// Where the parts of an alert go, relative to its top-left corner. It is measured before
// anything is drawn, because the box behind the parts is as tall as the wrapped message.
struct AlertLayout {
  float width = 0.0F;
  float height = 0.0F;
  float iconTop = 0.0F;
  float textLeft = 0.0F;
  float titleHeight = 0.0F;
  float firstLine = 0.0F;  ///< The height of the first line of text, the title's or the message's.
  float messageTop = 0.0F;
  float lineHeight = 0.0F;
  std::vector<std::string_view> lines;
  float actionTop = 0.0F;
  float close = 0.0F;  ///< The side of the close button; 0 without one.
};

AlertLayout Measure(const AlertProps& props) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  AlertLayout layout;
  layout.width = std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  layout.close = props.dismissible ? m.ForSize(Size::Small).height : 0.0F;
  layout.textLeft = m.padding + m.feedback.icon + m.spacing;
  const float close_room = layout.close > 0.0F ? layout.close : 0.0F;
  const float text_width = std::max(1.0F, layout.width - layout.textLeft - m.padding - close_room);
  if (!props.title.empty()) {
    const detail::ScopedFont font(theme.fonts.semibold, m.type.body);
    layout.titleHeight = ImGui::GetFontSize();
  }
  {
    const detail::ScopedFont font(theme.fonts.regular, m.type.body);
    layout.lineHeight = ImGui::GetFontSize();
    layout.lines = detail::WrapLines(props.message, text_width);
  }
  const bool both = layout.titleHeight > 0.0F && !layout.lines.empty();
  layout.messageTop = m.padding + layout.titleHeight + (both ? m.field.helperGap : 0.0F);
  float bottom = layout.messageTop + (static_cast<float>(layout.lines.size()) * layout.lineHeight);
  if (!props.actionLabel.empty()) {
    layout.actionTop = bottom + m.spacing;
    bottom = layout.actionTop + m.ForSize(Size::Small).height;
  }
  // The icon and the close button sit on the first line of text, whichever that is.
  layout.firstLine = layout.titleHeight > 0.0F ? layout.titleHeight : layout.lineHeight;
  layout.iconTop = std::floor(m.padding + ((layout.firstLine - m.feedback.icon) * 0.5F));
  layout.height = std::max(bottom, layout.iconTop + m.feedback.icon) + m.padding;
  return layout;
}

void DrawWords(const AlertProps& props, const AlertLayout& layout, ImVec2 origin) {
  const Theme& theme = CurrentTheme();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float left = origin.x + layout.textLeft;
  if (layout.titleHeight > 0.0F) {
    const detail::ScopedFont font(theme.fonts.semibold, theme.metrics.type.body);
    const float room = layout.width - layout.textLeft - theme.metrics.padding - layout.close;
    detail::DrawText(list, ImVec2(left, origin.y + theme.metrics.padding), theme.colors.text,
                     detail::FitText(props.title, std::max(0.0F, room)));
  }
  const detail::ScopedFont font(theme.fonts.regular, theme.metrics.type.body);
  float top = origin.y + layout.messageTop;
  for (const std::string_view line : layout.lines) {
    detail::DrawText(list, ImVec2(left, top), theme.colors.textSecondary,
                     {.shown = line, .truncated = false, .width = 0.0F});
    top += layout.lineHeight;
  }
}

// A square button with a cross, at the top right.
bool CloseButton(ImVec2 min, float side) {
  const Theme& theme = CurrentTheme();
  ImGui::SetCursorScreenPos(min);
  const bool clicked =
      ImGui::InvisibleButton("##close", ImVec2(side, side), ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 max(min.x + side, min.y + side);
  if (hovered) {
    detail::DrawBox(list, min, max,
                    {.fill = detail::Faded(theme.colors.text, 0.1F),
                     .rounding = theme.metrics.ForSize(Size::Small).rounding});
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  const ImU32 color = detail::Faded(hovered ? theme.colors.text : theme.colors.textSecondary);
  const float arm = std::round(side * 0.17F);
  const float stroke = std::max(1.5F, std::round(side * 0.06F));
  const ImVec2 centre(min.x + (side * 0.5F), min.y + (side * 0.5F));
  list.AddLine(ImVec2(centre.x - arm, centre.y - arm), ImVec2(centre.x + arm, centre.y + arm),
               color, stroke);
  list.AddLine(ImVec2(centre.x - arm, centre.y + arm), ImVec2(centre.x + arm, centre.y - arm),
               color, stroke);
  return clicked;
}

}  // namespace

AlertResult Alert(const char* id, const AlertProps& props) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  const AlertLayout layout = Measure(props);
  const ToneColors& tone = theme.colors.ForTone(props.tone);
  ImGui::PushID(id);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  detail::DrawBox(list, origin, ImVec2(origin.x + layout.width, origin.y + layout.height),
                  {.fill = tone.soft,
                   .border = tone.border,
                   .borderWidth = m.borderWidth,
                   .rounding = m.ForSize(Size::Medium).rounding});
  detail::DrawToneIcon(list, ImVec2(origin.x + m.padding, origin.y + layout.iconTop),
                       m.feedback.icon, props.tone, tone.indicator);
  DrawWords(props, layout, origin);

  AlertResult result;
  if (props.dismissible) {
    const float top = std::round(m.padding + ((layout.firstLine - layout.close) * 0.5F));
    const ImVec2 min(origin.x + layout.width - std::round(m.padding * 0.5F) - layout.close,
                     origin.y + std::max(0.0F, top));
    result.dismissed = CloseButton(min, layout.close);
  }
  if (!props.actionLabel.empty()) {
    ImGui::SetCursorScreenPos(ImVec2(origin.x + layout.textLeft, origin.y + layout.actionTop));
    result.actionClicked = Button("##action", {.label = props.actionLabel,
                                               .variant = ButtonVariant::Secondary,
                                               .size = Size::Small})
                               .clicked;
  }
  // One item over the whole box, so the alert takes its place in the layout.
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(layout.width, layout.height));
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
