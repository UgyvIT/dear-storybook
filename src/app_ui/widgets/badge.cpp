#include "widgets/badge.h"

#include <algorithm>
#include <cmath>
#include <string_view>

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr ImVec2 kPadding{6.0F, 1.0F};

}  // namespace

BadgeColors BadgeColorsOf(const Palette& palette, BadgeTone tone) noexcept {
  switch (tone) {
    case BadgeTone::kAccent:
      return {.fill = palette.accent, .text = palette.text_on_accent};
    case BadgeTone::kDanger:
      return {.fill = palette.danger, .text = palette.text_on_accent};
    case BadgeTone::kNeutral:
      break;
  }
  // A border-coloured chip stays visible on hovered and selected rows alike.
  return {.fill = palette.border_subtle, .text = palette.text_secondary};
}

ImVec2 BadgeSize(const Tokens& tokens, std::string_view text) {
  const FontScope font(tokens.fonts.semibold, type_size::kCaption);
  const ImVec2 size = ImGui::CalcTextSize(text.data(), text.data() + text.size());
  return {size.x + (2.0F * tokens.Px(kPadding.x)), size.y + (2.0F * tokens.Px(kPadding.y))};
}

void DrawBadge(ImDrawList& list, ImVec2 min, const Tokens& tokens, std::string_view text,
               BadgeTone tone) {
  const BadgeColors colors = BadgeColorsOf(*tokens.colors, tone);
  const ImVec2 size = BadgeSize(tokens, text);
  list.AddRectFilled(min, ImVec2(min.x + size.x, min.y + size.y), ToU32(colors.fill),
                     size.y * 0.5F);
  const FontScope font(tokens.fonts.semibold, type_size::kCaption);
  list.AddText(ImVec2(min.x + tokens.Px(kPadding.x), min.y + tokens.Px(kPadding.y)),
               ToU32(colors.text), text.data(), text.data() + text.size());
}

void Badge(const Tokens& tokens, std::string_view text, BadgeTone tone) {
  const ImVec2 size = BadgeSize(tokens, text);
  const float line = ImGui::GetTextLineHeight();
  const ImVec2 cursor = ImGui::GetCursorScreenPos();
  ImGui::Dummy(ImVec2(size.x, std::max(line, size.y)));
  DrawBadge(*ImGui::GetWindowDrawList(),
            ImVec2(cursor.x, cursor.y + std::floor(std::max(0.0F, line - size.y) * 0.5F)), tokens,
            text, tone);
}

}  // namespace dsb::app_ui
