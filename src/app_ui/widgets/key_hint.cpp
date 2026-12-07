#include "widgets/key_hint.h"

#include <cmath>
#include <string_view>

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr ImVec2 kPadding{5.0F, 1.0F};

ImVec2 TextSize(std::string_view keys) {
  return ImGui::CalcTextSize(keys.data(), keys.data() + keys.size());
}

}  // namespace

ImVec2 KeyHintSize(const Tokens& tokens, std::string_view keys) {
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  const ImVec2 text = TextSize(keys);
  return {text.x + (2.0F * tokens.Px(kPadding.x)), text.y + (2.0F * tokens.Px(kPadding.y))};
}

void DrawKeyHint(ImDrawList& list, ImVec2 min, const Tokens& tokens, std::string_view keys) {
  const Palette& p = *tokens.colors;
  const ImVec2 size = KeyHintSize(tokens, keys);
  const ImVec2 max(min.x + size.x, min.y + size.y);
  const float rounding = tokens.Px(metrics::kRadiusControl);
  list.AddRectFilled(min, max, ToU32(p.bg_sunken), rounding);
  list.AddRect(min, max, ToU32(p.border_strong), rounding, tokens.Px(1.0F));
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  list.AddText(ImVec2(min.x + tokens.Px(kPadding.x), min.y + tokens.Px(kPadding.y)),
               ToU32(p.text_secondary), keys.data(), keys.data() + keys.size());
}

void KeyHint(const Tokens& tokens, std::string_view keys) {
  const ImVec2 size = KeyHintSize(tokens, keys);
  const float line = ImGui::GetFrameHeight();
  const ImVec2 cursor = ImGui::GetCursorScreenPos();
  ImGui::Dummy(ImVec2(size.x, line));
  DrawKeyHint(*ImGui::GetWindowDrawList(),
              ImVec2(cursor.x, cursor.y + std::floor((line - size.y) * 0.5F)), tokens, keys);
}

}  // namespace dsb::app_ui
