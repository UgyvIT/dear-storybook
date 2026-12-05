#include "demo/ui/Card.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Button.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// Where the parts of a card go, from its top-left corner. It is measured before anything is
// drawn, because the box behind the parts is as tall as the wrapped body.
struct CardLayout {
  float width = 0.0F;
  float height = 0.0F;
  float subtitleTop = 0.0F;
  float bodyTop = 0.0F;
  float lineHeight = 0.0F;
  std::vector<std::string_view> lines;
  float footerTop = 0.0F;  ///< The separator above the buttons; 0 without a footer.
  float buttonsTop = 0.0F;
};

// The text block: title, subtitle and body, each below the one before; returns its bottom.
float MeasureText(const CardProps& props, CardLayout& layout) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  float y = m.paddingLarge;
  if (!props.title.empty()) {
    const detail::ScopedFont font(theme.fonts.semibold, m.type.large);
    y += ImGui::GetFontSize();
  }
  layout.subtitleTop = y + m.field.helperGap;
  if (!props.subtitle.empty()) {
    const detail::ScopedFont font(theme.fonts.regular, m.type.small);
    y = layout.subtitleTop + ImGui::GetFontSize();
  }
  const detail::ScopedFont font(theme.fonts.regular, m.type.body);
  layout.lineHeight = ImGui::GetFontSize();
  layout.lines = detail::WrapLines(props.body, layout.width - (2.0F * m.paddingLarge));
  if (!layout.lines.empty()) {
    layout.bodyTop = y + m.spacing;
    y = layout.bodyTop + (static_cast<float>(layout.lines.size()) * layout.lineHeight);
  }
  return y;
}

CardLayout Measure(const CardProps& props) {
  const Metrics& m = CurrentTheme().metrics;
  CardLayout layout;
  layout.width = props.width > 0.0F ? std::round(props.width * CurrentTheme().options.scale)
                                    : std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  const float bottom = MeasureText(props, layout) + m.paddingLarge;
  layout.height = bottom;
  if (props.footer) {
    // The footer is a band of its own: a separator, then the buttons with a tighter padding.
    const float band = std::round(m.paddingLarge * 0.75F);
    layout.footerTop = bottom;
    layout.buttonsTop = bottom + band;
    layout.height = layout.buttonsTop + m.ForSize(Size::Small).height + band;
  }
  return layout;
}

// A soft shadow: rounded rectangles that grow and fade, a little below the card.
void DrawShadow(ImDrawList& list, ImVec2 min, ImVec2 max, float rounding) {
  const Theme& theme = CurrentTheme();
  constexpr int kLayers = 6;
  const float blur = theme.metrics.spacing;
  const float drop = std::round(blur * 0.25F);
  // The shadow reaches past the card, where Dear ImGui clips the window's content away. The clip
  // grows by that reach, no more: a card at the edge of a view keeps its shadow, and a card
  // scrolled out of view leaks at most the shadow's width.
  const float reach = blur + drop;
  const ImVec2 clip_min = list.GetClipRectMin();
  const ImVec2 clip_max = list.GetClipRectMax();
  list.PushClipRect(ImVec2(clip_min.x - reach, clip_min.y - reach),
                    ImVec2(clip_max.x + reach, clip_max.y + reach), false);
  for (int layer = kLayers; layer >= 1; --layer) {
    const float grow = blur * static_cast<float>(layer) / static_cast<float>(kLayers);
    list.AddRectFilled(
        ImVec2(min.x - grow, min.y - grow + drop), ImVec2(max.x + grow, max.y + grow + drop),
        detail::Faded(theme.colors.shadow, 1.0F / static_cast<float>(kLayers)), rounding + grow);
  }
  list.PopClipRect();
}

void DrawWords(const CardProps& props, const CardLayout& layout, ImVec2 origin) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float left = origin.x + m.paddingLarge;
  const float room = layout.width - (2.0F * m.paddingLarge);
  if (!props.title.empty()) {
    const detail::ScopedFont font(theme.fonts.semibold, m.type.large);
    detail::DrawText(list, ImVec2(left, origin.y + m.paddingLarge), theme.colors.text,
                     detail::FitText(props.title, room));
  }
  if (!props.subtitle.empty()) {
    const detail::ScopedFont font(theme.fonts.regular, m.type.small);
    detail::DrawText(list, ImVec2(left, origin.y + layout.subtitleTop), theme.colors.textSecondary,
                     detail::FitText(props.subtitle, room));
  }
  const detail::ScopedFont font(theme.fonts.regular, m.type.body);
  float top = origin.y + layout.bodyTop;
  for (const std::string_view line : layout.lines) {
    detail::DrawText(list, ImVec2(left, top), theme.colors.text,
                     {.shown = line, .truncated = false, .width = 0.0F});
    top += layout.lineHeight;
  }
}

// The separator and the buttons, right-aligned: the primary at the end, the secondary before.
CardResult DrawFooter(const CardFooter& footer, const CardLayout& layout, ImVec2 origin) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float separator = origin.y + layout.footerTop;
  list.AddRectFilled(ImVec2(origin.x, separator),
                     ImVec2(origin.x + layout.width, separator + m.borderWidth),
                     detail::Faded(theme.colors.border));
  const ButtonProps primary{.label = footer.primaryLabel, .size = Size::Small};
  const ButtonProps secondary{
      .label = footer.secondaryLabel, .variant = ButtonVariant::Secondary, .size = Size::Small};
  float right = origin.x + layout.width - m.paddingLarge;
  CardResult result;
  if (!footer.primaryLabel.empty()) {
    right -= ButtonWidth(primary);
    ImGui::SetCursorScreenPos(ImVec2(right, origin.y + layout.buttonsTop));
    result.primaryClicked = Button("##primary", primary).clicked;
    right -= m.spacing;
  }
  if (!footer.secondaryLabel.empty()) {
    right -= ButtonWidth(secondary);
    ImGui::SetCursorScreenPos(ImVec2(right, origin.y + layout.buttonsTop));
    result.secondaryClicked = Button("##secondary", secondary).clicked;
  }
  return result;
}

}  // namespace

CardResult Card(const char* id, const CardProps& props) {
  const Theme& theme = CurrentTheme();
  const CardLayout layout = Measure(props);
  ImGui::PushID(id);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const ImVec2 max(origin.x + layout.width, origin.y + layout.height);
  const float rounding = theme.metrics.ForSize(Size::Medium).rounding;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (props.elevated) {
    DrawShadow(list, origin, max, rounding);
  }
  detail::DrawBox(list, origin, max,
                  {.fill = props.elevated ? theme.colors.raised : theme.colors.surface,
                   .border = theme.colors.border,
                   .borderWidth = theme.metrics.borderWidth,
                   .rounding = rounding});
  DrawWords(props, layout, origin);
  CardResult result;
  if (props.footer) {
    result = DrawFooter(*props.footer, layout, origin);
  }
  // One item over the whole card, so it takes its place in the layout.
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(layout.width, layout.height));
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
