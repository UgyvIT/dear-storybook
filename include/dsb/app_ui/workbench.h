#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/app_ui/touch_point.h"
#include "dsb/base/json.h"
#include "dsb/core/mode.h"
#include "dsb/services/workbench_service.h"

namespace dsb::app_ui {

/// How the workbench starts.
struct WorkbenchOptions {
  std::string program{};  ///< The storybook's command, shown beside the product name.
  /// The story opened first; empty: the one open when the workbench last closed, else the
  /// first registered story.
  std::string story{};
  std::optional<Mode> mode{};  ///< Empty: the mode the workbench last closed with.
  Json args = Json::object();  ///< Props for the first story, as `shot --args` takes them.
  /// Leaves out wall-clock measurements (render time, frame rate), for screenshots of the
  /// workbench that must compare equal from run to run.
  bool deterministic = false;
  /// Where settings.json and layout.ini live (DefaultSettingsDirectory); empty: nothing is
  /// loaded or saved.
  std::filesystem::path settings_dir{};
  /// In a web page, the page's address without its query, such as
  /// "https://example.com/demo_storybook.html": "Copy link" then gives a URL that reopens the
  /// story in the browser. Empty natively, where the link is a command line.
  std::string page_address{};
};

/// A window size in unscaled pixels.
struct WindowSize {
  int width = 0;
  int height = 0;
};

class WorkbenchUi;

/// The workbench GUI for front ends: the whole window drawn into the current ImGui context,
/// platform-free. The panels, theme and widgets behind it are private to dsb_app_ui.
class Workbench {
 public:
  Workbench(const services::WorkbenchService& service, WorkbenchOptions options);
  Workbench(const Workbench&) = delete;
  Workbench& operator=(const Workbench&) = delete;
  Workbench(Workbench&&) noexcept;
  Workbench& operator=(Workbench&&) noexcept;
  ~Workbench();

  /// Loads the fonts, enables docking and applies the theme at the display's `content_scale`.
  /// Once, with the context current, before the first Frame.
  void Setup(float content_scale);
  /// Draws one frame and steps the story; between NewFrame and Render.
  void Frame();
  /// Whether the next frame is needed right away (a running story animates, a finger is down).
  [[nodiscard]] bool WantsContinuousFrames() const;
  /// Takes a finger event between frames, with the context current. The workbench makes taps,
  /// drags, scrolling and pinches of them itself.
  void Touch(const TouchPoint& point);
  /// Whether a text field waits for typing and the finger on the screen, if any, taps it rather
  /// than scrolls past it: the moment to open a phone's on-screen keyboard. Between frames.
  [[nodiscard]] bool WantsKeyboard() const;
  /// Saves the settings and the panel layout now, as Shutdown does, and goes on running; any
  /// number of times, between frames. For pages, which can be closed without a Shutdown.
  void Save();
  /// Saves the settings and the panel layout; once, before the context goes away.
  void Shutdown();

  /// What the workbench shows, as one JSON object, for automated checks of a page in a browser
  /// (Module.dsbState() of a web build, see docs/web.md): the layout, the story and its mode,
  /// and whether a text field waits for typing. Between frames, with the context current.
  [[nodiscard]] std::string StateJson() const;

  /// The size the window had when the workbench last closed; zeros when unknown.
  [[nodiscard]] WindowSize SavedWindowSize() const;

  /// The per-user settings directory for the storybook named `program`
  /// (~/.config/dearstorybook/<program> on Linux); empty when the platform gives none.
  [[nodiscard]] static std::filesystem::path DefaultSettingsDirectory(std::string_view program);

 private:
  std::unique_ptr<WorkbenchUi> ui_;
};

}  // namespace dsb::app_ui
