#pragma once

#include <string_view>

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The size of a keycap chip showing `keys` ("Ctrl+K", "/"), at the current scale.
[[nodiscard]] ImVec2 KeyHintSize(const Tokens& tokens, std::string_view keys);

/// Draws the chip with its top-left corner at `min`, outside the layout: for hints inside other
/// widgets, such as the search box's "/".
void DrawKeyHint(ImDrawList& list, ImVec2 min, const Tokens& tokens, std::string_view keys);

/// The chip as a layout item, centred on a frame-height line so it sits beside buttons.
void KeyHint(const Tokens& tokens, std::string_view keys);

}  // namespace dsb::app_ui
