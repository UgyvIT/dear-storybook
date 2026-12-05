#include "prompt_texts.h"

#include <cctype>
#include <format>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/base/strings.h"

namespace dsb::mcp_tools {
namespace {

bool IsAlnum(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

char Upper(char c) {
  return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
}

// Where a new component should look for the style it is to match.
std::string NeighbourAdvice(const NewComponentFacts& facts) {
  if (!facts.neighbours.empty()) {
    return std::format("Match the components already in {}: read dsb://components/{{id}} for {}.",
                       facts.category, Join(facts.neighbours, ", "));
  }
  if (!facts.categories.empty()) {
    return std::format(
        "{} is a new category (the storybook has {}); read the docs of one or two components "
        "at dsb://components/{{id}} to match their style.",
        facts.category, Join(facts.categories, ", "));
  }
  return "It is the storybook's first component.";
}

std::string_view NewBaselineAdvice(bool write_allowed) {
  if (write_allowed) {
    return "New stories have no baselines yet. When the images look right, record them with "
           "accept_baseline for each story and test mode, and say so in your summary.";
  }
  return "New stories have no baselines yet, so their snapshot tests report missing baselines; "
         "that is expected. The user records them with `dearstorybook test "
         "--update-baselines` after reviewing the images.";
}

std::string_view ChangedBaselineAdvice(bool write_allowed) {
  if (write_allowed) {
    return "Accept a baseline with accept_baseline only after the user confirms that its change "
           "is intended.";
  }
  return "Do not try to change the baselines; the user accepts intended changes with "
         "`dearstorybook test --update-baselines`.";
}

}  // namespace

std::string PascalCase(std::string_view name) {
  std::string result;
  bool word_start = true;
  for (const char c : name) {
    if (!IsAlnum(c)) {
      word_start = true;
      continue;
    }
    result.push_back(word_start ? Upper(c) : c);
    word_start = false;
  }
  return result;
}

std::string NewComponentText(const NewComponentFacts& facts) {
  const std::string type = PascalCase(facts.name);
  return std::format(
      R"(Create a new component for this storybook: {0}.

What it is for: {1}

1. Read dsb://conventions and follow it exactly. {2}
2. Write `{3}Props`, `{3}Result`, the `{3}` function and its `Describe`, then `{3}.stories.cpp` with a `Default` story first and stories for the real use cases and the edges: empty and very long text, every enum value, both ends of every range, and every state.
3. Rebuild the storybook (with the reload tool when the server offers it) and check with list_stories that the new stories are there.
4. Look at it: render_matrix with themes ["dark", "light"] and scales ["100", "150", "200"]. Fix what looks wrong and look again.
5. run_tests with the filter "{0}/*": every smoke test must pass.
6. {4}

Finish with a short summary: the files you wrote, the stories, and anything you were unsure about.
)",
      facts.title, facts.description, NeighbourAdvice(facts), type,
      NewBaselineAdvice(facts.write_allowed));
}

std::string ReviewComponentText(const ReviewFacts& facts) {
  return std::format(
      R"(Review the component {0} ({1}) against the storybook's conventions. Report what you find; do not change any files.

1. Read dsb://conventions. The component's docs follow below; the schema of its args is at dsb://schema/{1}.
2. For each story ({2}), call get_story, then render_matrix with themes ["dark", "light"] and scales ["100", "200"].
3. Probe the edges with render: empty and very long text, every enum value, both ends of every range, and the states hover, pressed, focus and disabled.
4. run_tests with the filter "{0}/*".

Report what you found, most severe first, each with the story, mode and args that show it and the fix you suggest:
- contract violations: props without defaults, callbacks, global state, members without docs;
- visual defects: clipping, overlap, poor contrast or misalignment, in any theme or at any scale;
- missing coverage: edge cases or states no story shows, a missing Default story, an interactive component without a play script;
- failing tests.

The docs of {0}:

{3})",
      facts.title, facts.id, Join(facts.stories, ", "), facts.docs);
}

std::string VisualChangeText(const VisualChangeFacts& facts) {
  Json arguments = Json::object();
  if (!facts.filter.empty()) {
    arguments["filter"] = facts.filter;
  }
  arguments["kinds"] = Json::array({"snapshot"});
  const std::string scope = facts.filter.empty()
                                ? std::string("the stories")
                                : std::format("the stories matching \"{}\"", facts.filter);
  return std::format(
      R"(Describe how {0} now look different from their baselines.

1. Call run_tests with {1}.
2. For each failed case, call diff with its story and mode and study the image: the baseline on the left, the current image in the middle, the differing pixels highlighted on the right.
3. Write a change description a reviewer can follow without the images: for each changed story and mode, what moved, resized, changed colour, appeared or disappeared, where, and how many pixels differ. Group the cases that share one cause.
4. Say which changes look intended and which look like regressions, and why.

Cases with a missing baseline are new stories, not changes: list them separately. {2}
)",
      scope, arguments.dump(), ChangedBaselineAdvice(facts.write_allowed));
}

}  // namespace dsb::mcp_tools
