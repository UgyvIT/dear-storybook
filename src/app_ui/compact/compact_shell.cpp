#include "compact/compact_shell.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "compact/compact_nav.h"
#include "compact/compact_top_bar.h"
#include "theme/color.h"
#include "widgets/scopes.h"
#include "workbench_bars.h"

namespace dsb::app_ui {
namespace {

constexpr std::string_view kMore = "more";
constexpr float kSheetRowHeight = 48.0F;  // a thumb's target
constexpr float kSheetInset = 16.0F;
constexpr float kSheetIconGap = 12.0F;

// One row of the More sheet; returns whether it was tapped.
bool SheetRow(const Tokens& tokens, const Panel& panel, bool active) {
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 size(ImGui::GetContentRegionAvail().x, tokens.Px(kSheetRowHeight));
  const std::string id = "##sheet-" + std::string(panel.Id());
  const bool tapped = ImGui::InvisibleButton(id.c_str(), size, ImGuiButtonFlags_EnableNav);
  const Palette& p = *tokens.colors;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 max(min.x + size.x, min.y + size.y);
  if (active || ImGui::IsItemHovered() || ImGui::IsItemActive()) {
    list.AddRectFilled(min, max, ToU32(active ? p.bg_selected : p.bg_hover));
  }
  const ImU32 color = ToU32(active ? p.text_primary : p.text_secondary);
  float x = min.x + tokens.Px(kSheetInset);
  {
    const FontScope font(tokens.fonts.regular, type_size::kIcon);
    const std::string glyph = assets::IconUtf8(panel.Icon());
    list.AddText(ImVec2(x, std::round(min.y + ((size.y - ImGui::GetFontSize()) * 0.5F))), color,
                 glyph.c_str());
    x += ImGui::CalcTextSize(glyph.c_str()).x + tokens.Px(kSheetIconGap);
  }
  const FontScope font(active ? tokens.fonts.semibold : tokens.fonts.regular, type_size::kBody);
  const std::string title(panel.Title());
  list.AddText(ImVec2(x, std::round(min.y + ((size.y - ImGui::GetFontSize()) * 0.5F))),
               ToU32(p.text_primary), title.c_str());
  return tapped;
}

// `panel` alone between `top` and the bottom bar.
void DrawView(AppContext& app, Panel& panel, float top) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float bottom = viewport.WorkPos.y + viewport.WorkSize.y - BottomBarHeight(*app.tokens);
  ImGui::SetNextWindowPos(ImVec2(viewport.WorkPos.x, top));
  ImGui::SetNextWindowSize(ImVec2(viewport.WorkSize.x, std::max(0.0F, bottom - top)));
  const StyleScope border(ImGuiStyleVar_WindowBorderSize, 0.0F);
  const StyleScope rounding(ImGuiStyleVar_WindowRounding, 0.0F);
  if (panel.Edgeless()) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2());
  }
  // A window per panel, so that each keeps its scroll position while another is shown.
  const std::string name = "##compact-" + std::string(panel.Id());
  const bool open =
      ImGui::Begin(name.c_str(), nullptr, CombineFlags(kFixedWindowFlags, panel.WindowFlags()));
  if (panel.Edgeless()) {
    ImGui::PopStyleVar();
  }
  if (open) {
    panel.Show(app);
  }
  ImGui::End();
}

}  // namespace

Panel& CompactShell::Shown(std::string_view view) const {
  for (Panel* panel : bar_) {
    if (panel->Id() == view) {
      return *panel;
    }
  }
  for (Panel* panel : more_) {
    if (panel->Id() == view) {
      return *panel;
    }
  }
  return *bar_[1];  // the canvas
}

void CompactShell::Draw(AppContext& app, float top) {
  Panel& shown = Shown(app.state->compact_view);
  const std::string story = app.state->selected_story_id;
  DrawView(app, shown, top);
  // A story picked in the list is what the user wants to see next.
  if (&shown == bar_[0] && app.state->selected_story_id != story) {
    app.state->compact_view = std::string(bar_[1]->Id());
  }
  DrawBar(app);
  DrawMoreSheet(app);
  mode_.Draw(app);
}

void CompactShell::DrawTopBar(const AppContext& app) {
  switch (DrawCompactTopBar(app)) {
    case TopBarTap::kTitle:
      app.state->compact_view = std::string(bar_[0]->Id());
      break;
    case TopBarTap::kMode:
      mode_.Open();
      break;
    case TopBarTap::kNone:
      break;
  }
}

void CompactShell::DrawBar(AppContext& app) {
  std::vector<NavItem> items;
  items.reserve(bar_.size() + 1);
  for (const Panel* panel : bar_) {
    items.push_back({.id = panel->Id(), .label = panel->Title(), .icon = panel->Icon()});
  }
  items.push_back({.id = kMore, .label = "More", .icon = icons::kEllipsis});
  const Panel& shown = Shown(app.state->compact_view);
  const bool in_bar = std::ranges::find(bar_, &shown) != bar_.end();
  const std::string_view active = sheet_.IsOpen() || !in_bar ? kMore : shown.Id();
  if (const std::optional<std::string_view> tapped = DrawBottomBar(*app.tokens, items, active)) {
    if (*tapped == kMore) {
      sheet_.Open();
    } else {
      app.state->compact_view = std::string(*tapped);
    }
  }
}

void CompactShell::DrawMoreSheet(AppContext& app) {
  if (!sheet_.Begin(*app.tokens, "##more")) {
    return;
  }
  bool picked = false;
  for (const Panel* panel : more_) {
    if (SheetRow(*app.tokens, *panel, panel->Id() == app.state->compact_view)) {
      app.state->compact_view = std::string(panel->Id());
      picked = true;
    }
  }
  sheet_.End(picked || sheet_.ShouldClose());
}

}  // namespace dsb::app_ui
