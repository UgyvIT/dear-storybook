#pragma once

#include <vector>

#include "app_context.h"
#include "overlays/overlay_window.h"
#include "shortcut_sheet.h"
#include "shortcuts.h"

namespace dsb::app_ui {

/// The F1 sheet of every keyboard shortcut, in two columns of groups. F1, Escape, the close
/// button or a click beside it closes it.
class ShortcutOverlay {
 public:
  /// Opens the sheet on the next Draw, or closes it when it is open.
  void Toggle() noexcept { gate_.Toggle(); }

  /// Whether the sheet has the keyboard; the workbench's shortcuts stay off meanwhile.
  [[nodiscard]] bool HasKeyboard() const noexcept { return gate_.HasKeyboard(); }

  /// Draws the sheet while it is open. Once a frame, outside any window.
  void Draw(const AppContext& app);

 private:
  OverlayGate gate_{shortcut::kShortcutOverlay};
  std::vector<ShortcutGroup> groups_{};  ///< Built when the sheet opens.
};

}  // namespace dsb::app_ui
