#pragma once

#include <cstdint>

#include "dsb/assets/icons_lucide.h"

#include "panel.h"
#include "panels/save_story_dialog.h"

namespace dsb::app_ui {

/// The Controls panel: an editor for every prop of the live story (dsb::controls), "Reset all"
/// and "Save as story". Edits go straight into the story's args, so the canvas shows them on
/// the next frame.
class ControlsPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "controls"; }
  [[nodiscard]] std::string_view Title() const override { return "Controls"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kSlidersHorizontal; }
  void Draw(AppContext& app) override;
  /// The Save as story dialog. The workbench draws it every frame, outside any panel: a dialog
  /// the panel drew would close as soon as the panel did not draw, or drew in another window
  /// (a window narrowed to the compact layout shows the canvas alone).
  void DrawDialog(const AppContext& app);

 private:
  SaveStoryDialog save_dialog_;
  std::uint64_t args_generation_ = 0;  ///< The story's, when the panel last drew.
};

}  // namespace dsb::app_ui
