#pragma once

// dsb://stories/{id}/image.png: a story drawn in the default mode, as a PNG. Every story is
// listed, not only offered through the template, because filesystem clients such as mcpfs
// show listed resources as files and never expand templates.

#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/mcp/resource.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

inline constexpr std::string_view kStoryImageTemplate = "dsb://stories/{id}/image.png";

/// One resource per story, in list_stories order, titled with the story's path.
[[nodiscard]] std::vector<mcp::Resource> StoryImageResources(
    const services::WorkbenchService& service);

/// The template, for resources/templates/list.
[[nodiscard]] mcp::ResourceTemplate StoryImageTemplate();

/// Story `id` drawn as render draws it without arguments: the default mode, the story's args,
/// scaled down to the project's mcp.imageMaxSide. Fails as render does for an unknown or failing
/// story, and with kFailedPrecondition for a story that drew nothing.
[[nodiscard]] Expected<mcp::ResourceContents> DrawStoryImage(
    const services::WorkbenchService& service, std::string_view uri, std::string_view id);

}  // namespace dsb::mcp_tools
