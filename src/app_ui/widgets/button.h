#pragma once

#include <string_view>

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// How much a button asks for attention: the one primary action of a panel, ordinary actions,
/// quiet actions that sit in text ("Reset all"), and destructive ones.
enum class ButtonKind { kPrimary, kSecondary, kGhost, kDanger };

struct ButtonColors {
  ImVec4 fill;
  ImVec4 hovered;
  ImVec4 active;
  ImVec4 text;
  ImVec4 border;  ///< Fully transparent when the button has no outline.
};

/// The colours of a `kind` button. Text keeps 4.5:1 on the fill (on the panel, for a ghost).
[[nodiscard]] ButtonColors ButtonColorsOf(const Palette& palette, ButtonKind kind) noexcept;

/// A text button, led by `icon` when it is not 0. `label` may carry an ImGui "##id" suffix.
/// Returns whether it was clicked (or activated with the keyboard).
bool Button(const Tokens& tokens, std::string_view label, ButtonKind kind = ButtonKind::kSecondary,
            char32_t icon = 0);

/// The width Button takes, for laying out a row before drawing it.
[[nodiscard]] float ButtonWidth(const Tokens& tokens, std::string_view label,
                                ButtonKind kind = ButtonKind::kSecondary, char32_t icon = 0);

/// Lays out a row of buttons that wraps: called before each button with its ButtonWidth, it
/// keeps the button on the line when it fits in `width` after the `line` pixels already used
/// there, and starts a new line otherwise. `line` starts at 0 for the row's first button.
void FlowButton(float button, float width, float& line);

}  // namespace dsb::app_ui
