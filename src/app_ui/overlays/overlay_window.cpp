#include "overlays/overlay_window.h"

#include <algorithm>
#include <cmath>

#include "theme/color.h"

namespace dsb::app_ui {
namespace {

constexpr float kMargin = 24.0F;  // kept free on each side of a narrow workbench

}  // namespace

float OverlayBottom(const Tokens& tokens) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  return viewport.WorkPos.y + viewport.WorkSize.y - tokens.Px(kMargin);
}

void PlaceOverlay(const Tokens& tokens, float width, float top) {
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const float shown = std::min(tokens.Px(width), viewport.WorkSize.x - (2.0F * tokens.Px(kMargin)));
  const float y = std::round(viewport.WorkPos.y + (viewport.WorkSize.y * top));
  ImGui::SetNextWindowPos(
      ImVec2(std::round(viewport.WorkPos.x + ((viewport.WorkSize.x - shown) * 0.5F)), y));
  // ImGui keeps a popup as tall as the screen, not inside it: placed this far down, a phone's
  // overlay at twice the size ran off the screen, the end of what it scrolls out of reach.
  ImGui::SetNextWindowSizeConstraints(ImVec2(shown, 0.0F),
                                      ImVec2(shown, std::max(OverlayBottom(tokens) - y, 0.0F)));
}

OverlayLook::OverlayLook(const Tokens& tokens)
    : colors_({{ImGuiCol_PopupBg, tokens.colors->bg_raised},
               {ImGuiCol_Border, tokens.colors->border_strong}}),
      rounding_(ImGuiStyleVar_PopupRounding, tokens.Px(metrics::kRadiusPanel)),
      border_(ImGuiStyleVar_PopupBorderSize, tokens.Px(1.0F)),
      padding_(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.0F)) {}

void OverlayDivider(const Tokens& tokens) {
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, min.y + 0.5F),
                                      ImVec2(min.x + width, min.y + 0.5F),
                                      ToU32(tokens.colors->border_subtle));
  ImGui::Dummy(ImVec2(width, 1.0F));
}

bool ClickedOutsideWindow() {
  if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    return false;
  }
  const ImVec2 min = ImGui::GetWindowPos();
  const ImVec2 size = ImGui::GetWindowSize();
  return !ImGui::IsMouseHoveringRect(min, ImVec2(min.x + size.x, min.y + size.y), false);
}

void OverlayGate::Toggle() noexcept {
  request_ = HasKeyboard() ? Request::kClose : Request::kOpen;
}

bool OverlayGate::Begin(const char* id, ImGuiWindowFlags flags) {
  opened_now_ = request_ == Request::kOpen;
  close_asked_ = request_ == Request::kClose;
  request_ = Request::kNone;
  if (opened_now_) {
    ImGui::OpenPopup(id);
  }
  open_ = ImGui::BeginPopupModal(id, nullptr, CombineFlags(kOverlayFlags, flags));
  return open_;
}

bool OverlayGate::ShouldClose() const {
  return close_asked_ || ImGui::IsKeyPressed(ImGuiKey_Escape, false)
         || (chord_ != 0 && ImGui::IsKeyChordPressed(chord_))
         || (!opened_now_ && ClickedOutsideWindow());
}

void OverlayGate::End(bool close) {
  if (close) {
    ImGui::CloseCurrentPopup();
    open_ = false;
  }
  ImGui::EndPopup();
}

}  // namespace dsb::app_ui
