#include "compact/bottom_sheet.h"

#include <imgui.h>

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kMaxHeight = 0.7F;  // of the window: the workbench stays in sight above
constexpr float kTopPadding = 8.0F;

}  // namespace

bool BottomSheet::Begin(const Tokens& tokens, const char* id, float inset) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float width = viewport.WorkSize.x;
  ImGui::SetNextWindowPos(ImVec2(viewport.WorkPos.x, viewport.WorkPos.y + viewport.WorkSize.y),
                          ImGuiCond_Always, ImVec2(0.0F, 1.0F));
  ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0F),
                                      ImVec2(width, viewport.WorkSize.y * kMaxHeight));
  // The sheet paints its own background, rounded at the top only.
  const ColorScope colors({{ImGuiCol_PopupBg, WithAlpha(tokens.colors->bg_raised, 0.0F)}});
  const StyleScope border(ImGuiStyleVar_PopupBorderSize, 0.0F);
  const StyleScope rounding(ImGuiStyleVar_PopupRounding, 0.0F);
  const StyleScope padding(ImGuiStyleVar_WindowPadding,
                           ImVec2(tokens.Px(inset), tokens.Px(kTopPadding)));
  // It scrolls as the compact views do, by finger or wheel, without a scrollbar: one would sit
  // beside the background, which Dear ImGui clips to the room the scrollbar leaves.
  if (!gate_.Begin(id, ImGuiWindowFlags_NoScrollbar)) {
    return false;
  }
  const ImVec2 min = ImGui::GetWindowPos();
  const ImVec2 max(min.x + ImGui::GetWindowWidth(), min.y + ImGui::GetWindowHeight());
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float radius = tokens.Px(metrics::kRadiusPanel) * 2.0F;
  list.AddRectFilled(min, max, ToU32(tokens.colors->bg_raised), radius, ImDrawFlags_RoundTop);
  list.AddRect(min, ImVec2(max.x, max.y + radius), ToU32(tokens.colors->border_strong), radius,
               tokens.Px(1.0F), ImDrawFlags_RoundTop);
  return true;
}

}  // namespace dsb::app_ui
