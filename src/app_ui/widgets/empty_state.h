#pragma once

#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// What a panel shows when it has nothing to show (section 5.5 of the design).
struct EmptyStateContent {
  char32_t icon = 0;          ///< A large muted Lucide icon above the title; 0 for none.
  std::string_view title;     ///< "No stories match 'xyz'".
  std::string_view body{};    ///< One or two sentences on what to do; wrapped and centred.
  std::string_view action{};  ///< A link under the text, such as "Clear search".
  std::string_view code{};    ///< A snippet to copy, such as a minimal story.
};

/// Draws `content` centred in the rest of the current window, text wrapped at 360 px. The
/// snippet has a copy button that puts it on the clipboard. Returns whether the action link
/// was clicked.
bool EmptyState(const Tokens& tokens, const EmptyStateContent& content);

}  // namespace dsb::app_ui
