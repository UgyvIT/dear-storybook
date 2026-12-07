#pragma once

#include <memory>
#include <string>
#include <string_view>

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

/// The summary of a component's Markdown docs, which by convention is their first paragraph:
/// its lines joined by spaces, as docs wrap them in the source. Headings before it are skipped.
[[nodiscard]] std::string DocSummary(std::string_view markdown);

}  // namespace dsb::mcp_tools
