#pragma once

#include <string_view>

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// What a badge says about its number or word: a plain count, something new or selected, or a
/// problem.
enum class BadgeTone { kNeutral, kAccent, kDanger };

struct BadgeColors {
  ImVec4 fill;
  ImVec4 text;
};

/// The colours of a `tone` badge: always at least 4.5:1, since badges hold 12 px text.
[[nodiscard]] BadgeColors BadgeColorsOf(const Palette& palette, BadgeTone tone) noexcept;

/// The size of a badge showing `text`, at the current scale.
[[nodiscard]] ImVec2 BadgeSize(const Tokens& tokens, std::string_view text);

/// Draws the badge with its top-left corner at `min`, outside the layout: for badges placed
/// inside rows that lay themselves out.
void DrawBadge(ImDrawList& list, ImVec2 min, const Tokens& tokens, std::string_view text,
               BadgeTone tone = BadgeTone::kNeutral);

/// The badge as a layout item, centred on the current line.
void Badge(const Tokens& tokens, std::string_view text, BadgeTone tone = BadgeTone::kNeutral);

}  // namespace dsb::app_ui
