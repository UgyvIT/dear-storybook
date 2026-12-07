#include "skill.h"

#include <string>
#include <string_view>

#include "dsb/base/strings.h"

#include "skill_texts.h"

namespace dsb::mcp_tools {

std::string SkillName(std::string_view program) {
  std::string name;
  bool separate = false;
  for (const char c : program) {
    const char lower = LowerAscii(c);
    if ((lower >= 'a' && lower <= 'z') || (lower >= '0' && lower <= '9')) {
      if (separate && !name.empty()) {
        name += '-';
      }
      name += lower;
      separate = false;
    } else {
      separate = true;
    }
  }
  return name.empty() ? std::string("storybook") : name;
}

mcp::Skill WorkbenchSkill(const services::WorkbenchService& service,
                          const WorkbenchToolOptions& options) {
  const SkillFacts facts{.program = options.program,
                         .write_allowed = options.allow_write,
                         .gui_available = options.gui.has_value(),
                         .reload_available = options.supervised,
                         .modes = service.Modes()};
  return mcp::Skill{
      .name = SkillName(options.program),
      .description = SkillDescription(facts),
      .body = SkillOverview(facts),
      .files = {{.path = "workflows/new-component.md", .text = NewComponentWorkflow(facts)},
                {.path = "workflows/review-component.md", .text = ReviewComponentWorkflow(facts)},
                {.path = "workflows/visual-change.md", .text = VisualChangeWorkflow(facts)},
                {.path = "reference/modes.md", .text = ModesReference(facts)}}};
}

}  // namespace dsb::mcp_tools
