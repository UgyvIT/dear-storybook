// LaunchWorkbench for builds without the GUI shell (DSB_BUILD_GUI off).

#include <memory>
#include <string>

#include "gui_launcher.h"

namespace dsb::cli {

bool HasWindow() noexcept {
  return false;
}

Expected<int> LaunchWorkbench(const std::shared_ptr<const services::WorkbenchService>& /*service*/,
                              const app_ui::WorkbenchOptions& /*options*/,
                              int /*quit_after_frames*/) {
  return Unexpected(
      Error{.code = ErrorCode::kUnsupported, .message = std::string(kBuiltWithoutGui)});
}

}  // namespace dsb::cli
