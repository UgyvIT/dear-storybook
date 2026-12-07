#include "compact/compact_nav.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/assets/icons.h"

#include "theme/color.h"
#include "widgets/scopes.h"
#include "workbench_bars.h"

namespace dsb::app_ui {
namespace {

constexpr float kHeight = 56.0F;
constexpr float kIconSize = 20.0F;
constexpr float kIconLabelGap = 4.0F;
constexpr float kLabelGap = 4.0F;              // at least, between two items' labels
constexpr ImVec2 kHighlightInset{6.0F, 6.0F};  // the selection's background inside an item

struct Cell {
  ImVec2 min;
  ImVec2 max;
};

void DrawCentredText(ImDrawList& list, const Cell& cell, float y, ImU32 color,
                     const std::string& text) {
  const float width = ImGui::CalcTextSize(text.c_str()).x;
  list.AddText(ImVec2(std::round(cell.min.x + ((cell.max.x - cell.min.x - width) * 0.5F)), y),
               color, text.c_str());
}

// The face of an item's label: SemiBold for the selected one.
ImFont* LabelFont(const Tokens& tokens, bool active) {
  return active ? tokens.fonts.semibold : tokens.fonts.regular;
}

// Whether every label fits an item `width` wide, in the face it is drawn in. At twice the size
// on a phone "Controls" is wider than its fifth of the screen and ran into its neighbours.
bool LabelsFit(const Tokens& tokens, std::span<const NavItem> items, std::string_view active,
               float width) {
  const float room = std::floor(width) - tokens.Px(kLabelGap);
  return std::ranges::all_of(items, [&](const NavItem& item) {
    const FontScope font(LabelFont(tokens, item.id == active), type_size::kCaption);
    return ImGui::CalcTextSize(item.label.data(), item.label.data() + item.label.size()).x <= room;
  });
}

// One item: its button over the whole cell, then the look the button's state gives it; its
// icon alone, centred, without `labelled`.
bool DrawItem(const Tokens& tokens, const NavItem& item, const Cell& cell, bool active,
              bool labelled) {
  ImGui::SetCursorScreenPos(cell.min);
  const std::string id = "##nav-" + std::string(item.id);
  const bool tapped =
      ImGui::InvisibleButton(id.c_str(), ImVec2(cell.max.x - cell.min.x, cell.max.y - cell.min.y),
                             ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();
  const bool held = ImGui::IsItemActive();
  const Palette& p = *tokens.colors;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (active || hovered || held) {
    const ImVec2 inset(tokens.Px(kHighlightInset.x), tokens.Px(kHighlightInset.y));
    list.AddRectFilled(ImVec2(cell.min.x + inset.x, cell.min.y + inset.y),
                       ImVec2(cell.max.x - inset.x, cell.max.y - inset.y),
                       ToU32(active ? p.bg_selected : p.bg_hover),
                       tokens.Px(metrics::kRadiusControl));
  }
  const ImU32 color = ToU32(active ? p.text_primary : p.text_secondary);
  const float icon = tokens.Px(kIconSize);
  const float label = labelled ? tokens.Px(kIconLabelGap + type_size::kCaption) : 0.0F;
  const float top = std::round(cell.min.y + ((cell.max.y - cell.min.y - icon - label) * 0.5F));
  {
    const FontScope font(tokens.fonts.regular, kIconSize);
    DrawCentredText(list, cell, top, color, assets::IconUtf8(item.icon));
  }
  if (!labelled) {
    return tapped;
  }
  const FontScope font(LabelFont(tokens, active), type_size::kCaption);
  DrawCentredText(list, cell, top + icon + tokens.Px(kIconLabelGap), color,
                  std::string(item.label));
  return tapped;
}

}  // namespace

float BottomBarHeight(const Tokens& tokens) {
  return tokens.Px(kHeight);
}

std::optional<std::string_view> DrawBottomBar(const Tokens& tokens, std::span<const NavItem> items,
                                              std::string_view active) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float height = BottomBarHeight(tokens);
  const ImVec2 min(viewport.WorkPos.x, viewport.WorkPos.y + viewport.WorkSize.y - height);
  ImGui::SetNextWindowPos(min);
  ImGui::SetNextWindowSize(ImVec2(viewport.WorkSize.x, height));
  const StyleScope padding(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.0F));
  const StyleScope border(ImGuiStyleVar_WindowBorderSize, 0.0F);
  const StyleScope rounding(ImGuiStyleVar_WindowRounding, 0.0F);
  const ColorScope background(ImGuiCol_WindowBg, tokens.colors->bg_panel);
  std::optional<std::string_view> tapped;
  if (ImGui::Begin("##bottom-bar", nullptr,
                   CombineFlags(kFixedWindowFlags, ImGuiWindowFlags_NoScrollWithMouse))) {
    ImGui::GetWindowDrawList()->AddLine(min, ImVec2(min.x + viewport.WorkSize.x, min.y),
                                        ToU32(tokens.colors->border_subtle));
    const float width = viewport.WorkSize.x / static_cast<float>(items.size());
    const bool labelled = LabelsFit(tokens, items, active, width);
    for (std::size_t index = 0; index < items.size(); ++index) {
      const float left = std::round(min.x + (width * static_cast<float>(index)));
      const float right = std::round(min.x + (width * static_cast<float>(index + 1)));
      const Cell cell{.min = ImVec2(left, min.y), .max = ImVec2(right, min.y + height)};
      if (DrawItem(tokens, items[index], cell, items[index].id == active, labelled)) {
        tapped = items[index].id;
      }
    }
  }
  ImGui::End();
  return tapped;
}

}  // namespace dsb::app_ui
