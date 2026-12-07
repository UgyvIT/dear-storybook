#pragma once

#include <array>
#include <string>

#include "dsb/app_ui/workbench.h"
#include "dsb/services/workbench_service.h"

#include "app_state.h"
#include "commands.h"
#include "compact/compact_shell.h"
#include "overlays/command_palette.h"
#include "overlays/shortcut_overlay.h"
#include "panels/actions_panel.h"
#include "panels/canvas_panel.h"
#include "panels/code_panel.h"
#include "panels/controls_panel.h"
#include "panels/docs_panel.h"
#include "panels/logs_panel.h"
#include "panels/sidebar.h"
#include "settings.h"
#include "story_host.h"
#include "theme/tokens.h"
#include "touch/touch_translator.h"
#include "workbench_layout.h"

namespace dsb::app_ui {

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
  /// Stories animate, so a running one on screen needs every frame; a failed or missing one
  /// does not, nor one behind another view or tab, which waits for input instead. The Docs
  /// panel's thumbnails, one a frame, and fingers on the screen need every frame too.
  [[nodiscard]] bool WantsContinuousFrames() const;
  /// Takes a finger event between frames; see TouchTranslator. Once the finger's input has
  /// been answered, the workbench is sized for touch (AppState::touch).
  void Touch(const TouchPoint& point) {
    finger_ = true;
    touch_.OnTouch(point);
  }
  /// See Workbench::WantsKeyboard.
  [[nodiscard]] bool WantsKeyboard() const;
  /// Saves the settings and the dock layout when the options name a settings directory; any
  /// number of times, between frames.
  void Save();
  /// Saves, before the context goes away.
  void Shutdown() { Save(); }
  /// See Workbench::StateJson.
  [[nodiscard]] std::string StateJson() const;
  [[nodiscard]] WindowSize SavedWindowSize() const noexcept {
    if (saved_.window_width <= 0 || saved_.window_height <= 0) {
      return {};  // half a size, as settings edited by hand can hold, is none
    }
    return {.width = saved_.window_width, .height = saved_.window_height};
  }

  [[nodiscard]] AppState& State() noexcept { return state_; }
  [[nodiscard]] StoryHost& Story() noexcept { return story_; }
  [[nodiscard]] const StoryHost& Story() const noexcept { return story_; }
  [[nodiscard]] const AppContext& App() const noexcept { return app_; }

 private:
  // What a story is opened with, besides its id and props.
  struct SessionLook {
    Mode mode{};
    ForcedState forced{};
    std::string background{};
    bool operator==(const SessionLook&) const = default;
  };

  void Restore();
  void ApplyChromeTheme();
  void FollowPointer();
  void DrawBars();
  /// The registration banner while there is something to report; returns its height.
  float DrawBanner();
  void DrawPanels(float banner);
  [[nodiscard]] DefaultLayout Layout();
  void SyncStory();
  [[nodiscard]] SessionLook Look() const {
    return {.mode = state_.mode, .forced = state_.forced, .background = state_.canvas.background};
  }

  WorkbenchOptions options_;
  ModeSpace space_;
  Settings saved_{};
  AppState state_;
  StoryHost story_;
  CommandRegistry commands_;
  Tokens tokens_;
  float content_scale_ = 1.0F;              ///< The display's, from Setup.
  int applied_ui_scale_ = kDefaultUiScale;  ///< The interface size tokens_ was made for.
  AppContext app_;
  CanvasPanel canvas_;
  DocsPanel docs_;
  CodePanel code_{options_.program, options_.page_address};
  ControlsPanel controls_;
  ActionsPanel actions_;
  LogsPanel logs_;
  SidebarPanel sidebar_;
  CommandPalette palette_;
  ShortcutOverlay shortcuts_;
  std::array<Panel*, 3> compact_more_{&code_, &actions_, &logs_};
  CompactShell compact_{{&sidebar_, &canvas_, &controls_, &docs_}, compact_more_};
  TouchTranslator touch_;
  /// A finger has been used since the workbench was last sized for touch.
  bool finger_ = false;
  /// ImGui::GetTime() when a finger was last on the workbench.
  double last_touch_ = 0.0;
  /// How long after the last finger a moving mouse is not taken for a mouse.
  static constexpr double kTouchHysteresis = 1.0;
  /// How far apart, in unscaled pixels, the two clicks of a double click may land; Dear
  /// ImGui's default, and for two taps of a finger.
  static constexpr float kDoubleClickDistance = 6.0F;
  static constexpr float kDoubleTapDistance = 24.0F;
  bool banner_dismissed_ = false;
  std::string opened_story_{};
  SessionLook opened_look_{};
};

}  // namespace dsb::app_ui
