#pragma once

#include "dsb/app_ui/workbench.h"
#include "dsb/base/expected.h"
#include "dsb/services/workbench_service.h"

namespace dsb::cli {

/// Opens the workbench window and runs it until it is closed (or for `quit_after_frames`
/// frames, when positive). The exit code of the window; kUnsupported when this build has no
/// GUI or the machine has no display or OpenGL.
[[nodiscard]] Expected<int> LaunchWorkbench(const services::WorkbenchService& service,
                                            const app_ui::WorkbenchOptions& options,
                                            int quit_after_frames);

}  // namespace dsb::cli
