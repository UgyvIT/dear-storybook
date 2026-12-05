#pragma once

#include <string>
#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

struct SearchBoxOptions {
  std::string_view hint = "Search";
  std::string_view keys{};  ///< The shortcut that focuses the box, shown while it is idle.
  bool focus = false;       ///< Takes keyboard focus this frame (the shortcut was pressed).
};

/// A full-width search field with a magnifier, a clear button while it holds text and, while
/// it is empty and idle, the key hint of its shortcut. Escape clears the text, or releases the
/// focus when there is none. Returns whether the text changed.
bool SearchBox(const Tokens& tokens, const char* id, std::string& text,
               const SearchBoxOptions& options = {});

}  // namespace dsb::app_ui
