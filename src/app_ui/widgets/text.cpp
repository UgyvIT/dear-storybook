#include "widgets/text.h"

#include <cmath>
#include <string>

#include <imgui.h>

#include "dsb/base/strings.h"

#include "theme/color.h"
#include "widgets/scopes.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

void Unformatted(std::string_view text) {
  ImGui::TextUnformatted(text.data(), text.data() + text.size());
}

float HeadingSize(int level) noexcept {
  if (level <= 1) {
    return prose_size::kHeading1;
  }
  return level == 2 ? prose_size::kHeading2 : prose_size::kHeading3;
}

}  // namespace

const ImVec4& ToneColor(const Palette& palette, TextTone tone) noexcept {
  switch (tone) {
    case TextTone::kSecondary:
      return palette.text_secondary;
    case TextTone::kMuted:
      return palette.text_muted;
    case TextTone::kAccent:
      return palette.accent;
    case TextTone::kSuccess:
      return palette.success;
    case TextTone::kWarning:
      return palette.warning;
    case TextTone::kDanger:
      return palette.danger;
    case TextTone::kPrimary:
      break;
  }
  return palette.text_primary;
}

void Text(const Tokens& tokens, std::string_view text, TextTone tone) {
  const ColorScope color(ImGuiCol_Text, ToneColor(*tokens.colors, tone));
  Unformatted(text);
}

void WrappedText(const Tokens& tokens, std::string_view text, TextTone tone) {
  const ColorScope color(ImGuiCol_Text, ToneColor(*tokens.colors, tone));
  ImGui::PushTextWrapPos(0.0F);
  Unformatted(text);
  ImGui::PopTextWrapPos();
}

bool ClickableText(const Tokens& tokens, std::string_view text, TextTone tone,
                   std::string_view tooltip) {
  const IdScope id(text);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 size = ImGui::CalcTextSize(text.data(), text.data() + text.size());
  const bool clicked = ImGui::InvisibleButton("##link", size);
  const bool hovered = ImGui::IsItemHovered();
  const ImU32 color =
      ToU32(hovered ? tokens.colors->text_primary : ToneColor(*tokens.colors, tone));
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddText(min, color, text.data(), text.data() + text.size());
  if (hovered) {
    const float y = std::floor(min.y + size.y) - 0.5F;
    list.AddLine(ImVec2(min.x, y), ImVec2(min.x + size.x, y), color);
  }
  if (!tooltip.empty()) {
    static_cast<void>(ItemTooltip(tokens, tooltip));
  }
  return clicked;
}

void MonoText(const Tokens& tokens, std::string_view text, TextTone tone) {
  const FontScope font(tokens.fonts.mono, type_size::kMono);
  Text(tokens, text, tone);
}

void SectionLabel(const Tokens& tokens, std::string_view text) {
  const FontScope font(tokens.fonts.semibold, type_size::kCaption);
  Text(tokens, ToUpperAscii(text), TextTone::kMuted);
}

void Heading(const Tokens& tokens, std::string_view text, int level) {
  const FontScope font(tokens.fonts.semibold, HeadingSize(level));
  Text(tokens, text);
}

}  // namespace dsb::app_ui
