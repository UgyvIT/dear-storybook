#pragma once

// The words of the storybook's skill, apart from the code that assembles it, so that they can be
// read and reviewed as text. The skill carries what the prompts carry for clients that read
// skills but not prompts, such as filesystem clients.

#include <string>

#include "dsb/core/mode.h"

namespace dsb::mcp_tools {

/// What the skill's texts are written from.
struct SkillFacts {
  std::string program{};          ///< The storybook's command, e.g. "demo_storybook".
  bool write_allowed = false;     ///< accept_baseline and save_story are offered.
  bool gui_available = false;     ///< open_in_gui is offered.
  bool reload_available = false;  ///< reload is offered: the server runs under its supervisor.
  ModeSpace modes{};              ///< The values of each mode axis.
};

/// The skill's one-line description, for the client's index.
[[nodiscard]] std::string SkillDescription(const SkillFacts& facts);

/// SKILL.md below its front matter: what the storybook is, the tools in working order, the
/// rules, and links to the files below.
[[nodiscard]] std::string SkillOverview(const SkillFacts& facts);

/// workflows/new-component.md.
[[nodiscard]] std::string NewComponentWorkflow(const SkillFacts& facts);

/// workflows/review-component.md.
[[nodiscard]] std::string ReviewComponentWorkflow(const SkillFacts& facts);

/// workflows/visual-change.md.
[[nodiscard]] std::string VisualChangeWorkflow(const SkillFacts& facts);

/// reference/modes.md: the mode syntax and this storybook's values on each axis.
[[nodiscard]] std::string ModesReference(const SkillFacts& facts);

}  // namespace dsb::mcp_tools
