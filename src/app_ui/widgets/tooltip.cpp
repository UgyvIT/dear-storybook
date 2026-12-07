#include "widgets/tooltip.h"

#include <string_view>

#include <imgui.h>

#include "widgets/key_hint.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kMaxWidth = 320.0F;
constexpr ImVec2 kPadding{8.0F, 6.0F};

}  // namespace

bool ItemTooltip(const Tokens& tokens, std::string_view text, std::string_view keys) {
  if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
    return false;
  }
  ShowTooltip(tokens, text, keys);
  return true;
}

void ShowTooltip(const Tokens& tokens, std::string_view text, std::string_view keys) {
  const StyleScope padding(ImGuiStyleVar_WindowPadding,
                           ImVec2(tokens.Px(kPadding.x), tokens.Px(kPadding.y)));
  const StyleScope spacing(ImGuiStyleVar_ItemSpacing,
                           ImVec2(tokens.Px(metrics::kItemSpacing.x), 0.0F));
  if (!ImGui::BeginTooltip()) {
    return;
  }
  ImGui::PushTextWrapPos(tokens.Px(kMaxWidth));
  {
    const ColorScope color(ImGuiCol_Text, tokens.colors->text_primary);
    if (!keys.empty()) {
      ImGui::AlignTextToFramePadding();  // the key hint is a frame-height item
    }
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
  }
  ImGui::PopTextWrapPos();
  if (!keys.empty()) {
    ImGui::SameLine();
    KeyHint(tokens, keys);
  }
  ImGui::EndTooltip();
}

}  // namespace dsb::app_ui
