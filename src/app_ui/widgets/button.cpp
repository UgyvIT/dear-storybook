#include "widgets/button.h"

#include <string>
#include <string_view>

#include "dsb/assets/icons.h"

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {

ButtonColors ButtonColorsOf(const Palette& p, ButtonKind kind) noexcept {
  const ImVec4 none = WithAlpha(p.bg_panel, 0.0F);
  switch (kind) {
    case ButtonKind::kPrimary:
      return {.fill = p.accent,
              .hovered = p.accent_hover,
              .active = p.accent_hover,
              .text = p.text_on_accent,
              .border = none};
    case ButtonKind::kGhost:
      return {.fill = none,
              .hovered = p.bg_hover,
              .active = p.bg_selected,
              .text = p.text_primary,
              .border = none};
    case ButtonKind::kDanger:
      return {.fill = p.danger,
              .hovered = WithAlpha(p.danger, 0.85F),
              .active = WithAlpha(p.danger, 0.75F),
              .text = p.text_on_accent,
              .border = none};
    case ButtonKind::kSecondary:
      break;
  }
  // The outline keeps a raised button visible where bg_raised equals the panel (light theme).
  return {.fill = p.bg_raised,
          .hovered = p.bg_hover,
          .active = p.bg_selected,
          .text = p.text_primary,
          .border = p.border_strong};
}

namespace {

ImFont* FaceOf(const Tokens& tokens, ButtonKind kind) {
  return kind == ButtonKind::kPrimary ? tokens.fonts.semibold : tokens.fonts.regular;
}

std::string CaptionOf(std::string_view label, char32_t icon) {
  std::string text = icon == 0 ? std::string() : assets::IconUtf8(icon) + " ";
  text.append(label);
  return text;
}

}  // namespace

float ButtonWidth(const Tokens& tokens, std::string_view label, ButtonKind kind, char32_t icon) {
  const FontScope font(FaceOf(tokens, kind), type_size::kBody);
  const std::string text = CaptionOf(label, icon);
  return ImGui::CalcTextSize(text.c_str(), nullptr, true).x
         + (2.0F * ImGui::GetStyle().FramePadding.x);
}

void FlowButton(float button, float width, float& line) {
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  if (line > 0.0F && line + gap + button <= width) {
    ImGui::SameLine();
    line += gap + button;
  } else {
    line = button;
  }
}

bool Button(const Tokens& tokens, std::string_view label, ButtonKind kind, char32_t icon) {
  const ButtonColors colors = ButtonColorsOf(*tokens.colors, kind);
  const ColorScope scope{{ImGuiCol_Button, colors.fill},
                         {ImGuiCol_ButtonHovered, colors.hovered},
                         {ImGuiCol_ButtonActive, colors.active},
                         {ImGuiCol_Text, colors.text},
                         {ImGuiCol_Border, colors.border}};
  const StyleScope border(ImGuiStyleVar_FrameBorderSize,
                          colors.border.w > 0.0F ? tokens.Px(1.0F) : 0.0F);
  const FontScope font(FaceOf(tokens, kind), type_size::kBody);
  return ImGui::Button(CaptionOf(label, icon).c_str());
}

}  // namespace dsb::app_ui
