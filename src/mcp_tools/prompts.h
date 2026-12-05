#pragma once

#include <vector>

#include "dsb/mcp/prompt.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

/// The storybook's prompts, in the order prompts/list reports them:
/// - new_component (name, category, description): write a component the conventions' way;
/// - review_component (component): review one against the conventions, changing nothing;
/// - describe_visual_change (filter?): turn failing snapshots into a change description.
/// They check their arguments against the storybook (an existing title, an unknown component,
/// a filter that matches nothing) and mention accept_baseline only when it is offered.
/// `service` must outlive the prompts.
[[nodiscard]] std::vector<mcp::Prompt> WorkbenchPrompts(const services::WorkbenchService& service,
                                                        const WorkbenchToolOptions& options);

}  // namespace dsb::mcp_tools
