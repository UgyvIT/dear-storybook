#include "registration_banner.h"

#include <cmath>
#include <format>
#include <span>
#include <string>
#include <string_view>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "imgui_flags.h"
#include "theme/color.h"
#include "widgets/button.h"
#include "widgets/icon_button.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kHeight = 36.0F;
constexpr float kInset = 12.0F;
constexpr float kTintAlpha = 0.10F;
constexpr float kMinSummary = 160.0F;  // the summary's room before the copy button drops its label
constexpr std::string_view kCopy = "Copy details";
constexpr ImGuiWindowFlags kFlags =
    CombineFlags(ImGuiWindowFlags_NoDecoration, ImGuiWindowFlags_NoMove, ImGuiWindowFlags_NoDocking,
                 ImGuiWindowFlags_NoSavedSettings, ImGuiWindowFlags_NoBringToFrontOnFocus,
                 ImGuiWindowFlags_NoScrollWithMouse);

}  // namespace

std::string RegistrationSummary(std::span<const Error> errors) {
  if (errors.empty()) {
    return {};
  }
  const std::string& first = errors.front().message;
  if (errors.size() == 1) {
    return std::format("A story could not be registered: {}", first);
  }
  return std::format("{} stories could not be registered. {} (and {} more)", errors.size(), first,
                     errors.size() - 1);
}

std::string RegistrationDetails(std::span<const Error> errors) {
  std::string details;
  for (const Error& error : errors) {
    details += error.ToString() + "\n";
  }
  return details;
}

float RegistrationBannerHeight(const Tokens& tokens) {
  return tokens.Hit(kHeight);
}

bool DrawRegistrationBanner(const Tokens& tokens, std::span<const Error> errors, float top) {
  const Palette& p = *tokens.colors;
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  const ImVec2 pos(viewport.WorkPos.x, top);
  const ImVec2 size(viewport.WorkSize.x, RegistrationBannerHeight(tokens));
  ImGui::SetNextWindowPos(pos);
  ImGui::SetNextWindowSize(size);
  const StyleScope padding(ImGuiStyleVar_WindowPadding,
                           ImVec2(tokens.Px(kInset), (size.y - ImGui::GetFrameHeight()) * 0.5F));
  const StyleScope border(ImGuiStyleVar_WindowBorderSize, 0.0F);
  const StyleScope rounding(ImGuiStyleVar_WindowRounding, 0.0F);
  const ColorScope background(ImGuiCol_WindowBg, p.bg_panel);
  bool dismissed = false;
  if (ImGui::Begin("##registration-banner", nullptr, kFlags)) {
    ImDrawList& list = *ImGui::GetWindowDrawList();
    const ImVec2 max(pos.x + size.x, pos.y + size.y);
    list.AddRectFilled(pos, max, ToU32(WithAlpha(p.warning, kTintAlpha)));
    list.AddLine(ImVec2(pos.x, max.y - 1.0F), ImVec2(max.x, max.y - 1.0F), ToU32(p.border_subtle));
    ImGui::AlignTextToFramePadding();
    Text(tokens, assets::IconUtf8(icons::kTriangleAlert), TextTone::kWarning);
    ImGui::SameLine();
    // The summary ends in an ellipsis a gap before the buttons; the full list is one click away.
    // The copy button keeps only its icon where its label would leave the summary too little
    // room (a phone at one and a half times the size).
    const ImVec2 text_min = ImGui::GetCursorScreenPos();
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float dismiss = gap + ImGui::GetFrameHeight() + tokens.Px(kInset);
    const float labelled = ButtonWidth(tokens, kCopy, ButtonKind::kGhost, icons::kCopy);
    const bool label = max.x - dismiss - labelled - text_min.x >= tokens.Px(kMinSummary);
    const float buttons = (label ? labelled : ImGui::GetFrameHeight()) + dismiss;
    const float right = max.x - buttons - gap;
    ImGui::PushClipRect(text_min, ImVec2(right, max.y), true);
    Text(tokens, FitToWidth(RegistrationSummary(errors), right - text_min.x), TextTone::kPrimary);
    ImGui::PopClipRect();
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(ImVec2(max.x - buttons, text_min.y));
    if (label ? Button(tokens, kCopy, ButtonKind::kGhost, icons::kCopy)
              : IconButton(tokens, "##copy", icons::kCopy, {.tooltip = kCopy})) {
      ImGui::SetClipboardText(RegistrationDetails(errors).c_str());
    }
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(
        ImVec2(max.x - tokens.Px(kInset) - ImGui::GetFrameHeight(), text_min.y));
    dismissed = IconButton(tokens, "##dismiss", icons::kX, {.tooltip = "Dismiss"});
  }
  ImGui::End();
  return dismissed;
}

}  // namespace dsb::app_ui
