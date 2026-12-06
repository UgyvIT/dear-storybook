// LaunchWorkbench for builds without the GUI shell (DSB_BUILD_GUI off).

#include "gui_launcher.h"

namespace dsb::cli {

bool HasWindow() noexcept {
  return false;
}

Expected<int> LaunchWorkbench(const std::shared_ptr<const services::WorkbenchService>& /*service*/,
                              const app_ui::WorkbenchOptions& /*options*/,
                              int /*quit_after_frames*/) {
  return Unexpected(Error{.code = ErrorCode::kUnsupported,
                          .message = "This storybook was built without the GUI; configure it "
                                     "with -DDSB_BUILD_GUI=ON (the 'dev' preset does)"});
}

}  // namespace dsb::cli
