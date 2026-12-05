#pragma once

// The storybook's tools, one factory per tool. Each captures the service by reference; the
// service must outlive the tool.

#include "dsb/mcp/tool.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

[[nodiscard]] mcp::Tool ListComponentsTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool ListStoriesTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool GetStoryTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool RenderTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool RenderMatrixTool(const services::WorkbenchService& service);
/// `write_allowed`: accept_baseline is offered, so the description can point to it.
[[nodiscard]] mcp::Tool RunTestsTool(const services::WorkbenchService& service, bool write_allowed);
[[nodiscard]] mcp::Tool DiffTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool GetLogsTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool AcceptBaselineTool(const services::WorkbenchService& service);
[[nodiscard]] mcp::Tool SaveStoryTool(const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
