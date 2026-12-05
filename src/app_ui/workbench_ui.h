#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/mode.h"
#include "dsb/services/workbench_service.h"

#include "app_state.h"
#include "commands.h"
#include "panels/canvas_panel.h"
#include "panels/controls_panel.h"
#include "story_host.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// How the workbench starts.
struct WorkbenchOptions {
  std::string program{};  ///< The storybook's command, shown beside the product name.
  std::string story{};    ///< The story opened first; empty: the first registered story.
  Mode mode{};
  Json args = Json::object();  ///< Props for the first story, as `shot --args` takes them.
  /// Leaves out wall-clock measurements (render time, frame rate), for screenshots of the
  /// workbench that must compare equal from run to run.
  bool deterministic = false;
};

/// The whole workbench window: the toolbar, the docked panels, the status bar, and the live
/// story they share. It draws into the current ImGui context and knows nothing of the
/// platform, so the SDL3 shell and the UI snapshot tests run the same code.
class WorkbenchUi {
 public:
  WorkbenchUi(const services::WorkbenchService& service, WorkbenchOptions options);

  /// Loads the fonts, enables docking and applies the theme at `content_scale` (the display's
  /// scale, 2 on a HiDPI screen). Once, with the context current, before the first Frame.
  void Setup(float content_scale);
  /// Draws one frame and steps the story; between NewFrame and Render.
  void Frame();
  /// Stories animate, so a running one needs every frame; a failed or missing one does not.
  [[nodiscard]] bool WantsContinuousFrames() const;

  [[nodiscard]] AppState& State() noexcept { return state_; }
  [[nodiscard]] const StoryHost& Story() const noexcept { return story_; }

 private:
  // What a story is opened with, besides its id and props.
  struct SessionLook {
    Mode mode{};
    ForcedState forced{};
    std::string background{};
    bool operator==(const SessionLook&) const = default;
  };

  void ApplyChromeTheme();
  void DrawBars(const AppContext& app);
  void DrawPanels(AppContext& app);
  void SyncStory();
  [[nodiscard]] SessionLook Look() const;

  const services::WorkbenchService* service_;
  WorkbenchOptions options_;
  ModeSpace space_;
  AppState state_;
  StoryHost story_;
  CommandRegistry commands_;
  Tokens tokens_;
  CanvasPanel canvas_;
  ControlsPanel controls_;
  std::string opened_story_{};
  SessionLook opened_look_{};
};

}  // namespace dsb::app_ui
