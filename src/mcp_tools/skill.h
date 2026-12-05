#pragma once

#include <string>
#include <string_view>

#include "dsb/mcp/skill.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

/// The skill's name for a storybook command: lowercase, with every run of other characters
/// turned into one hyphen, e.g. "demo-storybook" for "demo_storybook"; "storybook" when nothing
/// is left.
[[nodiscard]] std::string SkillName(std::string_view program);

/// The storybook as an MCP skill: SKILL.md with the tools in working order and the rules, the
/// workflows of the prompts (new component, review, visual change) and the mode syntax with the
/// storybook's own values. Its texts are fixed when it is made: the mode space and whether the
/// write tools are offered.
[[nodiscard]] mcp::Skill WorkbenchSkill(const services::WorkbenchService& service,
                                        const WorkbenchToolOptions& options);

}  // namespace dsb::mcp_tools
