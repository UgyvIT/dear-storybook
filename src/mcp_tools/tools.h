#pragma once

// The storybook's tools, one factory per tool. Each captures the service by reference; the
// service must outlive the tool.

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
/// Starts the window through `launcher`, which the tool keeps a copy of.
[[nodiscard]] mcp::Tool OpenInGuiTool(const services::WorkbenchService& service,
                                      GuiLauncher launcher);
[[nodiscard]] mcp::Tool AcceptBaselineTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool SaveStoryTool(const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
