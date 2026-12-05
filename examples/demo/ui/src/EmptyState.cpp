#include "demo/ui/EmptyState.h"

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

// The sizes of the normal and the compact empty state.
struct EmptySizes {
  float padding = 0.0F;  ///< Above and below the content.
  float gap = 0.0F;      ///< Between the icon, the text and the action.
  float disc = 0.0F;
  float titleSize = 0.0F;  ///< Unscaled, like every font size.
  float messageSize = 0.0F;
  Size button = Size::Medium;
};

EmptySizes SizesFor(bool compact, const Metrics& m) {
  if (compact) {
    return {.padding = m.padding,
            .gap = m.spacing,
            .disc = m.feedback.emptyIconCompact,
            .titleSize = m.type.body,
            .messageSize = m.type.small,
            .button = Size::Small};
  }
  return {.padding = 2.0F * m.padding,
          .gap = m.padding,
          .disc = m.feedback.emptyIcon,
          .titleSize = m.type.large,
          .messageSize = m.type.body,
          .button = Size::Medium};
}

// Where the parts go, from the top of the empty state; measured first, so the whole can be
// centred and take its place in the layout as one item.
struct EmptyLayout {
  float width = 0.0F;
  float height = 0.0F;
  float titleTop = 0.0F;
  float messageTop = 0.0F;
  float lineHeight = 0.0F;
  std::vector<std::string_view> lines;
  float actionTop = 0.0F;
};

EmptyLayout Measure(const EmptyStateProps& props, const EmptySizes& sizes) {
  const Theme& theme = CurrentTheme();
  EmptyLayout layout;
  layout.width = std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  float y = sizes.padding;
  if (!props.icon.empty()) {
    y += sizes.disc + sizes.gap;
  }
  layout.titleTop = y;
  if (!props.title.empty()) {
    const detail::ScopedFont font(theme.fonts.semibold, sizes.titleSize);
    y += ImGui::GetFontSize() + std::round(sizes.gap * 0.5F);
  }
  layout.messageTop = y;
  {
    const detail::ScopedFont font(theme.fonts.regular, sizes.messageSize);
    layout.lineHeight = ImGui::GetFontSize();
    layout.lines = detail::WrapLines(props.message,
                                     std::min(layout.width, theme.metrics.feedback.emptyTextWidth));
    y += static_cast<float>(layout.lines.size()) * layout.lineHeight;
  }
  if (!props.actionLabel.empty()) {
    layout.actionTop = y + sizes.gap;
    y = layout.actionTop + theme.metrics.ForSize(sizes.button).height;
  }
  layout.height = y + sizes.padding;
  return layout;
}

// The icon glyph, centred in a disc of the quiet hover tint, which shows on every surface.
void DrawIcon(ImDrawList& list, std::string_view icon, ImVec2 centre, float disc) {
  const Theme& theme = CurrentTheme();
  list.AddCircleFilled(centre, disc * 0.5F, detail::Faded(theme.colors.subtleHovered));
  // Half the disc, in unscaled font units: Dear ImGui applies the scale to fonts itself.
  const detail::ScopedFont font(theme.fonts.regular, (disc / theme.options.scale) * 0.5F);
  const ImVec2 size = ImGui::CalcTextSize(icon.data(), icon.data() + icon.size());
  const ImVec2 position(std::floor(centre.x - (size.x * 0.5F)),
                        std::floor(centre.y - (ImGui::GetFontSize() * 0.5F)));
  detail::DrawText(list, position, theme.colors.textSecondary,
                   {.shown = icon, .truncated = false, .width = size.x});
}

// A line of text centred on `centre_x`, shortened to `width` if it must be.
void DrawCentred(ImDrawList& list, std::string_view text, float centre_x, float top, float width,
                 ImU32 color) {
  const detail::FittedText fitted = detail::FitText(text, width);
  detail::DrawText(list, ImVec2(std::floor(centre_x - (fitted.width * 0.5F)), top), color, fitted);
}

}  // namespace

EmptyStateResult EmptyState(const char* id, const EmptyStateProps& props) {
  const Theme& theme = CurrentTheme();
  const EmptySizes sizes = SizesFor(props.compact, theme.metrics);
  const EmptyLayout layout = Measure(props, sizes);
  ImGui::PushID(id);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float centre_x = std::round(origin.x + (layout.width * 0.5F));
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (!props.icon.empty()) {
    DrawIcon(list, props.icon, ImVec2(centre_x, origin.y + sizes.padding + (sizes.disc * 0.5F)),
             sizes.disc);
  }
  if (!props.title.empty()) {
    const detail::ScopedFont font(theme.fonts.semibold, sizes.titleSize);
    DrawCentred(list, props.title, centre_x, origin.y + layout.titleTop, layout.width,
                theme.colors.text);
  }
  {
    const detail::ScopedFont font(theme.fonts.regular, sizes.messageSize);
    float top = origin.y + layout.messageTop;
    for (const std::string_view line : layout.lines) {
      DrawCentred(list, line, centre_x, top, layout.width, theme.colors.textSecondary);
      top += layout.lineHeight;
    }
  }
  EmptyStateResult result;
  if (!props.actionLabel.empty()) {
    const ButtonProps button{.label = props.actionLabel, .size = sizes.button};
    const float width = std::min(ButtonWidth(button), layout.width);
    ImGui::SetCursorScreenPos(
        ImVec2(std::round(centre_x - (width * 0.5F)), origin.y + layout.actionTop));
    result.actionClicked = Button("##action", button).clicked;
  }
  // One item over the whole area, so the empty state takes its place in the layout.
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(layout.width, layout.height));
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
