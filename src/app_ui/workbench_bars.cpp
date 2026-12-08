#include "workbench_bars.h"

#include <imgui.h>

#include "imgui_flags.h"
#include "theme/color.h"

namespace dsb::app_ui {
namespace {

constexpr ImGuiWindowFlags kFixed = kFixedWindowFlags;
constexpr float kBarInset = 12.0F;

struct Strip {
  ImVec2 pos;
  ImVec2 size;
};

// With touch the toolbar holds tap targets, as the compact layout's always does: it is as tall.
Strip ToolbarStrip(const Tokens& tokens, LayoutClass layout = LayoutClass::kDesktop) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float height = layout == LayoutClass::kCompact || tokens.touch
                           ? metrics::kCompactToolbarHeight
                           : metrics::kToolbarHeight;
  return {.pos = viewport.WorkPos, .size = ImVec2(viewport.WorkSize.x, tokens.Px(height))};
}

Strip StatusStrip(const Tokens& tokens) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float height = tokens.Px(metrics::kStatusBarHeight);
  return {.pos = ImVec2(viewport.WorkPos.x, viewport.WorkPos.y + viewport.WorkSize.y - height),
          .size = ImVec2(viewport.WorkSize.x, height)};
}

// A bar: the panel colour, a hairline towards the content, items centred vertically.
bool BeginStrip(const char* id, const Tokens& tokens, const Strip& strip, float item_height,
                bool line_below) {
  ImGui::SetNextWindowPos(strip.pos);
  ImGui::SetNextWindowSize(strip.size);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(tokens.Px(kBarInset), (strip.size.y - item_height) * 0.5F));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, tokens.colors->bg_panel);
  const bool open =
      ImGui::Begin(id, nullptr, CombineFlags(kFixed, ImGuiWindowFlags_NoScrollWithMouse));
  ImGui::PopStyleColor();
  ImGui::PopStyleVar(3);
  const float y = line_below ? strip.pos.y + strip.size.y - 1.0F : strip.pos.y;
  ImGui::GetWindowDrawList()->AddLine(ImVec2(strip.pos.x, y), ImVec2(strip.pos.x + strip.size.x, y),
                                      ToU32(tokens.colors->border_subtle));
  return open;
}

}  // namespace

bool BeginToolbar(const Tokens& tokens, LayoutClass layout) {
  return BeginStrip("##toolbar", tokens, ToolbarStrip(tokens, layout), ImGui::GetFrameHeight(),
                    true);
}

bool BeginStatusBar(const Tokens& tokens) {
  const bool open =
      BeginStrip("##status", tokens, StatusStrip(tokens), tokens.Px(type_size::kCaption), false);
  ImGui::PushFont(tokens.fonts.regular, type_size::kCaption);
  return open;
}

void EndToolbar() {
  ImGui::End();
}

void EndStatusBar() {
  ImGui::PopFont();
  ImGui::End();
}

float BelowToolbar(const Tokens& tokens, LayoutClass layout) {
  const Strip top = ToolbarStrip(tokens, layout);
  return top.pos.y + top.size.y;
}

bool BeginDockHost(const Tokens& tokens, float banner) {
  const Strip top = ToolbarStrip(tokens);
  const Strip bottom = StatusStrip(tokens);
  const float y = BelowToolbar(tokens) + banner;
  ImGui::SetNextWindowPos(ImVec2(top.pos.x, y));
  ImGui::SetNextWindowSize(ImVec2(top.size.x, bottom.pos.y - y));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2());
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
  const bool open = ImGui::Begin(
      "##dock-host", nullptr,
      CombineFlags(kFixed, ImGuiWindowFlags_NoNavFocus, ImGuiWindowFlags_NoBackground));
  ImGui::PopStyleVar(3);
  return open;
}

void EndDockHost() {
  ImGui::End();
}

bool BeginPanel(const Panel& panel) {
  if (panel.Edgeless()) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2());
  }
  // A panel that appears does not take the keyboard: the focused window's tab is the one its
  // dock node shows, so appearing panels would otherwise pick the tabs at the first launch.
  const bool open =
      ImGui::Begin(WindowName(panel).c_str(), nullptr,
                   CombineFlags(panel.WindowFlags(), ImGuiWindowFlags_NoFocusOnAppearing));
  if (panel.Edgeless()) {
    ImGui::PopStyleVar();
  }
  return open;
}

}  // namespace dsb::app_ui
