#pragma once

#include <memory>

#include "dsb/mcp/resource.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

/// The storybook's reference pages, for a model to read before it writes or reviews code, and
/// its pictures:
/// - dsb://conventions: the component contract and the project's own rules;
/// - dsb://components/{id}: a component's docs (props table, usage, stories), in Markdown;
/// - dsb://schema/{id}: the JSON Schema of a component's or story's args;
/// - dsb://stories/{id}/image.png: a story drawn in the default mode.
/// The list names the conventions, both pages of every component and every story's image; the
/// service is read on every request, so it follows a reloaded storybook. `service` must outlive
/// the provider.
[[nodiscard]] std::unique_ptr<mcp::ResourceProvider> WorkbenchResources(
    const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
