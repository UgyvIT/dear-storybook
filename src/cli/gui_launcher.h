#pragma once

#include <memory>
#include <string_view>

#include "dsb/app_ui/workbench.h"
#include "dsb/base/expected.h"
#include "dsb/services/workbench_service.h"

namespace dsb::cli {

/// Why a build without the workbench window cannot open it.
inline constexpr std::string_view kBuiltWithoutGui =
    "This storybook was built without the GUI; configure it with -DDSB_BUILD_GUI=ON (the 'dev' "
    "preset does)";

/// Whether this build has the workbench window (DSB_BUILD_GUI). Whether the machine can show
/// it, with a display and OpenGL, is known only when it opens.
[[nodiscard]] bool HasWindow() noexcept;

/// Opens the workbench window and runs it until it is closed (or for `quit_after_frames`
/// frames, when positive). The exit code of the window; kUnsupported when this build has no
/// GUI or the machine has no display or OpenGL. In the browser it returns 0 as soon as the
/// workbench runs, which then keeps `service` for as long as the page is open.
[[nodiscard]] Expected<int> LaunchWorkbench(
    const std::shared_ptr<const services::WorkbenchService>& service,
    const app_ui::WorkbenchOptions& options, int quit_after_frames);

}  // namespace dsb::cli
