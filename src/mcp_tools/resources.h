#pragma once

#include <memory>

#include "dsb/mcp/resource.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

/// The storybook's reference pages, for a model to read before it writes or reviews code:
/// - dsb://conventions: the component contract and the project's own rules;
/// - dsb://components/{id}: a component's docs (props table, usage, stories), in Markdown;
/// - dsb://schema/{id}: the JSON Schema of a component's or story's args.
/// The list names the conventions and both pages of every component; the service is read on
/// every request, so it follows a reloaded storybook. `service` must outlive the provider.
[[nodiscard]] std::unique_ptr<mcp::ResourceProvider> WorkbenchResources(
    const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
