#include "widgets/icon_button.h"

#include <cmath>
#include <string>

#include <imgui.h>

#include "dsb/assets/icons.h"

#include "theme/color.h"
#include "widgets/scopes.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

struct Look {
  ImVec4 fill;
  ImVec4 icon;
};

Look LookOf(const Palette& p, bool selected, bool hovered, bool held) {
  if (held || selected) {
    return {.fill = p.bg_selected, .icon = selected ? p.accent : p.text_primary};
  }
  if (hovered) {
    return {.fill = p.bg_hover, .icon = p.text_primary};
  }
  return {.fill = WithAlpha(p.bg_hover, 0.0F), .icon = p.text_secondary};
}

}  // namespace

bool IconButton(const Tokens& tokens, const char* id, char32_t icon,
                const IconButtonOptions& options) {
  const float side =
      options.size > 0.0F ? tokens.Hit(options.size) : std::round(ImGui::GetFrameHeight());
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 max(min.x + side, min.y + side);
  const bool clicked = ImGui::InvisibleButton(id, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
  const Look look =
      LookOf(*tokens.colors, options.selected, ImGui::IsItemHovered(), ImGui::IsItemActive());

  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (look.fill.w > 0.0F) {
    list.AddRectFilled(min, max, ToU32(look.fill), tokens.Px(metrics::kRadiusControl));
  }
  const std::string glyph = assets::IconUtf8(icon);
  {
    const FontScope font(tokens.fonts.regular, type_size::kIcon);
    const ImVec2 size = ImGui::CalcTextSize(glyph.c_str());
    list.AddText(ImVec2(std::round(min.x + ((side - size.x) * 0.5F)),
                        std::round(min.y + ((side - size.y) * 0.5F))),
                 ToU32(look.icon), glyph.c_str());
  }
  if (!options.tooltip.empty()) {
    ItemTooltip(tokens, options.tooltip, options.keys);
  }
  return clicked;
}

}  // namespace dsb::app_ui
