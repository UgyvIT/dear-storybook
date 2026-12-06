#pragma once

#include <array>
#include <cstdint>

#include <imgui.h>

#include "app_context.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// Where the compact top bar puts its parts in the bar from `min` to `max`.
struct TopBarLayout {
  ImVec2 title_min;  ///< The open story's name, which opens the story list.
  ImVec2 title_max;
  /// The buttons' top-left corners, left to right: the mode sheet, restart, the command palette.
  std::array<ImVec2, 3> buttons{};
  float button = 0.0F;  ///< Their side.
};

[[nodiscard]] TopBarLayout LayOutTopBar(const Tokens& tokens, ImVec2 min, ImVec2 max);

/// What was tapped in the top bar that the compact layout answers.
enum class TopBarTap : std::uint8_t { kNone, kTitle, kMode };

/// The compact layout's top bar, in the toolbar's window: the open story's component over its
/// name, then the buttons for the mode sheet, restarting the story and the command palette;
/// the last two run their commands.
[[nodiscard]] TopBarTap DrawCompactTopBar(const AppContext& app);

}  // namespace dsb::app_ui
