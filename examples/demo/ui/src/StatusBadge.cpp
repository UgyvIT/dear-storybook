#include "demo/ui/StatusBadge.h"

#include <algorithm>
#include <cfloat>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// Hovering adds the outline a filled badge lacks, or the tint an outlined one lacks, so the
// badge answers the mouse without changing size.
detail::BoxStyle PillStyle(const StatusBadgeProps& props, const ToneColors& tone, bool hovered,
                           const Metrics& metrics) {
  return {.fill = (props.filled || hovered) ? tone.soft : 0U,
          .border = (!props.filled || hovered) ? tone.border : 0U,
          .borderWidth = metrics.borderWidth,
          .rounding = metrics.badge.height * 0.5F};
}

}  // namespace

StatusBadgeResult StatusBadge(const char* id, const StatusBadgeProps& props) {
  const Theme& theme = CurrentTheme();
  const BadgeMetrics& metrics = theme.metrics.badge;
  const ToneColors& tone = theme.colors.ForTone(props.tone);
  StatusBadgeResult result;
  {
    const detail::ScopedFont font(props.bold ? theme.fonts.semibold : theme.fonts.regular,
                                  metrics.fontSize);
    const float chrome = (2.0F * metrics.paddingX) + metrics.dotSize + metrics.gap;
    const float limit = props.maxWidth > 0.0F ? props.maxWidth * theme.options.scale : FLT_MAX;
    const detail::FittedText text = detail::FitText(props.text, std::max(0.0F, limit - chrome));
    result.truncated = text.truncated;
    result.clicked = ImGui::InvisibleButton(id, ImVec2(chrome + text.width, metrics.height),
                                            ImGuiButtonFlags_EnableNav);
    result.hovered = ImGui::IsItemHovered();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    detail::DrawBox(list, min, max, PillStyle(props, tone, result.hovered, theme.metrics));
    const float radius = metrics.dotSize * 0.5F;
    const ImVec2 dot(min.x + metrics.paddingX + radius, (min.y + max.y) * 0.5F);
    list.AddCircleFilled(dot, radius, detail::Faded(tone.indicator));
    const float text_left = min.x + metrics.paddingX + metrics.dotSize + metrics.gap;
    detail::DrawText(list, ImVec2(text_left, detail::CentredTextTop(min.y, metrics.height)),
                     tone.text, text);
  }
  if (result.truncated && ImGui::BeginItemTooltip()) {
    ImGui::TextUnformatted(props.text.data(), props.text.data() + props.text.size());
    ImGui::EndTooltip();
  }
  return result;
}

}  // namespace demo::ui
