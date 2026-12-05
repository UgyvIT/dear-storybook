#pragma once

// What the shortcut sheet (F1) lists, apart from drawing it.

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "commands.h"

namespace dsb::app_ui {

/// One action and the keys that do it: "Focus search", {"/", "Ctrl+F"}.
struct ShortcutLine {
  std::string action{};
  std::vector<std::string> keys{};
  bool operator==(const ShortcutLine&) const = default;
};

/// A titled group of lines, such as "Canvas".
struct ShortcutGroup {
  std::string title{};
  std::vector<ShortcutLine> lines{};
};

/// Every command with a shortcut, grouped by the first part of its id ("canvas.zoom-in" is in
/// "Canvas") in registration order, and the keys that panels answer to themselves: the story
/// tree's, and the canvas's mouse and Escape.
[[nodiscard]] std::vector<ShortcutGroup> BuildShortcutSheet(std::span<const Command> commands);

/// Where to break `groups` into two columns of about the same height, whole groups each: the
/// index of the first group of the right column. At least 1 when there are groups.
[[nodiscard]] std::size_t SplitColumns(std::span<const ShortcutGroup> groups);

}  // namespace dsb::app_ui
