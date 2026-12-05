#pragma once

#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/mode.h"
#include "dsb/services/workbench_service.h"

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
  /// Whether the next frame is needed right away (a running story animates).
  [[nodiscard]] bool WantsContinuousFrames() const;

 private:
  std::unique_ptr<WorkbenchUi> ui_;
};

}  // namespace dsb::app_ui
