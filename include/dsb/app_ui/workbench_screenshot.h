#pragma once

// The workbench drawn into an image without a window: the hidden `screenshot-ui` command
// uses it for the README's screenshot, and anyone can use it to see the workbench in CI.

#include "dsb/app_ui/workbench.h"
#include "dsb/base/expected.h"
#include "dsb/image/image.h"
#include "dsb/services/workbench_service.h"

namespace dsb::app_ui {

struct ScreenshotOptions {
  /// The story, mode and props to show. The settings directory is ignored, so a screenshot
  /// neither reads nor changes the user's settings; wall-clock readings are left out.
  WorkbenchOptions workbench{};
  WindowSize size{.width = 1440, .height = 900};
  bool light = false;  ///< The light workbench instead of the dark one.
  float scale = 1.0F;  ///< The display's content scale: 2 draws as a HiDPI screen would.
  int frames = 8;      ///< Frames run before the capture, so the layout and story settle.
};

/// Runs the workbench in an ImGui context of its own, drawn by the software renderer, and
/// returns its last frame. The caller's ImGui context, if any, stays current afterwards.
/// Fails with kInvalidArgument for a size outside 1 x 1 to 8192 x 8192, a scale outside
/// 0.5 to 4, or no frames.
[[nodiscard]] Expected<Image> RenderWorkbenchScreenshot(const services::WorkbenchService& service,
                                                        const ScreenshotOptions& options);

}  // namespace dsb::app_ui
