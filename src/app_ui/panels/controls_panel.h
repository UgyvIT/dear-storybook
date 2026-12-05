#pragma once

#include "dsb/services/workbench_service.h"

#include "panels/save_story_dialog.h"
#include "story_host.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The Controls panel: an editor for every prop of the live story (dsb::controls), "Reset all"
/// and "Save as story". Edits go straight into the story's args, so the canvas shows them on
/// the next frame.
class ControlsPanel {
 public:
  /// Draws the panel body into the current window.
  void Draw(const Tokens& tokens, StoryHost& story, const services::WorkbenchService& service);

 private:
  SaveStoryDialog save_dialog_;
};

}  // namespace dsb::app_ui
