#include "prompt_texts.h"

#include <format>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/describe/cpp_initializer.h"

namespace dsb::mcp_tools {
namespace {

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

}  // namespace

std::string JsonList(const std::vector<std::string>& words) {
  std::vector<std::string> quoted;
  quoted.reserve(words.size());
  for (const std::string& word : words) {
    quoted.push_back(Json(word).dump());  // escaped: a host's theme name may hold a quote
  }
  return std::format("[{}]", Join(quoted, ", "));
}

std::vector<std::string> ScaleWords(const ModeSpace& modes) {
  std::vector<std::string> words;
  words.reserve(modes.scales.size());
  for (const int scale : modes.scales) {
    words.push_back(std::to_string(scale));
  }
  return words;
}

std::string RenderMatrixCall(const ModeSpace& modes) {
  return std::format("render_matrix with themes {} and scales {}", JsonList(modes.themes),
                     JsonList(ScaleWords(modes)));
}

std::string NewBaselineAdvice(bool write_allowed, std::string_view program) {
  if (write_allowed) {
    return "New stories have no baselines yet. When the images look right, record them with "
           "accept_baseline for each story and test mode, and say so in your summary.";
  }
  return std::format(
      "New stories have no baselines yet, so their snapshot tests report missing baselines; that "
      "is expected. The user records them with `{} test --update-baselines` after reviewing the "
      "images.",
      program);
}

std::string ChangedBaselineAdvice(bool write_allowed, std::string_view program) {
  if (write_allowed) {
    return "Accept a baseline with accept_baseline only after the user confirms that its change "
           "is intended.";
  }
  return std::format(
      "Do not try to change the baselines; the user accepts intended changes with `{} test "
      "--update-baselines`.",
      program);
}

std::string NewComponentText(const NewComponentFacts& facts) {
  // The conventions name the props, result and story file after the component.
  const std::string type = describe::PascalCaseName(facts.name);
  return std::format(
      R"(Create a new component for this storybook: {0}.

What it is for: {1}

1. Read dsb://conventions and follow it exactly. {2}
2. Write `{3}Props`, `{3}Result`, the `{3}` function and its `Describe`, then `{3}.stories.cpp` with a `Default` story first and stories for the real use cases and the edges: {5}, and every state.
3. Rebuild the storybook (with the reload tool when the server offers it) and check with list_stories that the new stories are there.
4. Look at it: {6}. Fix what looks wrong and look again.
5. run_tests with the filter "{7}--*": every smoke test must pass.
6. {4}

Finish with a short summary: the files you wrote, the stories, and anything you were unsure about.
)",
      facts.title, facts.description, NeighbourAdvice(facts), type,
      NewBaselineAdvice(facts.write_allowed, facts.program), kEdgeCases,
      RenderMatrixCall(facts.modes), MakeComponentId(facts.title));
}

std::string ReviewComponentText(const ReviewFacts& facts) {
  return std::format(
      R"(Review the component {0} ({1}) against the storybook's conventions. Report what you find; do not change any files.

1. Read dsb://conventions. The component's docs follow below; the schema of its args is at dsb://schema/{1}.
2. For each story ({2}), call get_story, then {4}.
3. Probe the edges with render: {5}, and the states hover, pressed, focus and disabled.
4. run_tests with the filter "{1}--*".

{6}

The docs of {0}:

{3})",
      facts.title, facts.id, Join(facts.stories, ", "), facts.docs, RenderMatrixCall(facts.modes),
      kEdgeCases, kReviewReport);
}

std::string VisualChangeText(const VisualChangeFacts& facts) {
  Json arguments = Json::object();
  if (!facts.filter.empty()) {
    arguments["filter"] = facts.filter;
  }
  arguments["kinds"] = Json::array({"snapshot"});
  const std::string scope = facts.filter.empty()
                                ? std::string("the stories")
                                : std::format("the stories matching {}", Json(facts.filter).dump());
  return std::format(
      R"(Describe how {0} now look different from their baselines.

1. Call run_tests with {1}.
2. For each failed case, call diff with its story and mode and study the image: the baseline on the left, the current image in the middle, the differing pixels highlighted on the right.
3. Write a change description a reviewer can follow without the images: for each changed story and mode, what moved, resized, changed colour, appeared or disappeared, where, and how many pixels differ. Group the cases that share one cause.
4. Say which changes look intended and which look like regressions, and why.

Cases with a missing baseline are new stories, not changes: list them separately. {2}
)",
      scope, arguments.dump(), ChangedBaselineAdvice(facts.write_allowed, facts.program));
}

}  // namespace dsb::mcp_tools
