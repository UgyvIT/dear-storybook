#pragma once

// The storybook's tools, one factory per tool. Each captures the service by reference; the
// service must outlive the tool.

#include <functional>

#include "dsb/base/expected.h"
#include "dsb/mcp/tool.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

[[nodiscard]] mcp::Tool ListComponentsTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool ListStoriesTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool GetStoryTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool RenderTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool RenderMatrixTool(const services::WorkbenchService& service);
/// The description points to accept_baseline when it is offered, else to the CLI.
[[nodiscard]] mcp::Tool RunTestsTool(const services::WorkbenchService& service,
                                     const WorkbenchToolOptions& options);
[[nodiscard]] mcp::Tool DiffTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool GetLogsTool(const services::WorkbenchService& service);

/// Restarts the storybook after a successful build: the supervisor's RestartWorker.
using WorkerRestart = std::function<Expected<void>()>;

/// Runs the project's build and, when it succeeds, `restart`. Without `restart` (the worker's
/// copy, which only lists the tool, since the supervisor serves its calls) a call fails at once.
[[nodiscard]] mcp::Tool ReloadTool(const services::WorkbenchService& service,
                                   WorkerRestart restart);
/// Starts the window through `launcher`, which the tool keeps a copy of.
[[nodiscard]] mcp::Tool OpenInGuiTool(const services::WorkbenchService& service,
                                      GuiLauncher launcher);
[[nodiscard]] mcp::Tool AcceptBaselineTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool SaveStoryTool(const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
