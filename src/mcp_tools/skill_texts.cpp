#include "skill_texts.h"

#include <format>
#include <string_view>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/core/mode_matrix.h"

#include "prompt_texts.h"

namespace dsb::mcp_tools {
namespace {

// "`a`, `b`, `c`".
std::string Quoted(const std::vector<std::string>& words) {
  std::vector<std::string> quoted;
  quoted.reserve(words.size());
  for (const std::string& word : words) {
    quoted.push_back(std::format("`{}`", word));
  }
  return Join(quoted, ", ");
}

// A JSON array of strings, as a tool argument: ["a", "b"].
std::string JsonList(const std::vector<std::string>& words) {
  std::vector<std::string> quoted;
  quoted.reserve(words.size());
  for (const std::string& word : words) {
    quoted.push_back(std::format("\"{}\"", word));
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

std::string ViewportWords(const ModeSpace& modes) {
  std::vector<std::string> words;
  words.reserve(modes.viewports.size());
  for (const Viewport& viewport : modes.viewports) {
    words.push_back(std::format("`{}` ({}x{})", viewport.preset, viewport.width, viewport.height));
  }
  return Join(words, ", ");
}

// The tools only some servers offer.
std::string OptionalToolLines(const SkillFacts& facts) {
  std::string lines;
  if (facts.reload_available) {
    lines +=
        "- **reload** rebuilds the storybook after you change C++ source and restarts this "
        "server on it; when the build fails, the running storybook stays and reload lists the "
        "compiler's diagnostics.\n";
  }
  if (facts.gui_available) {
    lines +=
        "- **open_in_gui** opens a story in the workbench window on the user's screen, for "
        "the user to look at and try; to look yourself, use render.\n";
  }
  if (facts.write_allowed) {
    lines +=
        "- **accept_baseline** records an inspected image as the new baseline, and "
        "**save_story** keeps changed args as a new story. Both write project files: ask "
        "the user first.\n";
  }
  return lines;
}

// How the new code gets into the running storybook.
std::string_view RebuildAdvice(const SkillFacts& facts) {
  return facts.reload_available
             ? "Call reload, which rebuilds the storybook and restarts this server, and fix "
               "what its diagnostics report until it builds"
             : "Rebuild the storybook and restart this server, which is the storybook's own "
               "program";
}

}  // namespace

std::string SkillDescription(const SkillFacts& facts) {
  return std::format(
      "Work on the {} storybook's C++ Dear ImGui components: find and render stories, test them "
      "against their baselines, and write or review components with this server's tools.",
      facts.program);
}

std::string SkillOverview(const SkillFacts& facts) {
  return std::format(
      R"(# The {0} storybook

{0} is a storybook of C++ Dear ImGui components. Each component has stories: named starting states with args. A deterministic software renderer draws them, so the same story, args and mode always give the same image, and the snapshot tests compare each image with a baseline PNG. A changed image is a changed component or changed args, never noise.

## Tools, in working order

- **list_components** and **list_stories** show what exists. Story ids such as `display-status-badge--default` are what the other tools take; filters are globs on ids and title paths, such as `Display/*`.
- **get_story** gives a story's args schema, initial args, C++ snippet and test modes. Read it before changing args.
- **render** draws one story, with its metrics, logs and actions. Change args, mode, viewport, forced states or background to see a variant.
- **render_matrix** draws a story in many modes on one contact sheet: the quickest check of a change across themes, densities and scales.
- **run_tests** runs the smoke tests (the story draws without errors or warnings) and the snapshot tests (the image matches its baseline). Give it a filter: the whole storybook takes long.
- **diff** shows one story's baseline, current image and differing pixels side by side.
- **get_logs** shows what the server logged, when a tool misbehaves.
{1}
## Resources

- `dsb://conventions`: the contract every component follows and the project's own rules. Read it before writing or reviewing a component.
- `dsb://components/<id>`: a component's docs, with its props table, usage and stories.
- `dsb://schema/<id>`: the JSON Schema of a component's or a story's args.
- `dsb://stories/<id>/image.png`: a story drawn in the default mode; render draws it in other modes and with other args.

## Rules

- Look before you claim: render after every change, and check the modes with render_matrix.
- Modes are strings such as `light,compact,150`; [the modes reference](reference/modes.md) lists this storybook's values.
- {2}

## Tasks

- [Write a new component](workflows/new-component.md)
- [Review a component](workflows/review-component.md)
- [Describe how the images changed](workflows/visual-change.md)
)",
      facts.program, OptionalToolLines(facts),
      ChangedBaselineAdvice(facts.write_allowed, facts.program));
}

std::string NewComponentWorkflow(const SkillFacts& facts) {
  return std::format(
      R"(# Write a new component

1. Read `dsb://conventions` and follow it exactly. Find the components of the same category with list_components and read the docs of one or two at `dsb://components/<id>`, to match their style.
2. Write `<Name>Props`, `<Name>Result`, the `<Name>` function and its `Describe`, then `<Name>.stories.cpp` with a `Default` story first and stories for the real use cases and the edges: empty and very long text, every enum value, both ends of every range, and every state.
3. {3}; then check with list_stories that the new stories are there.
4. Look at it: render_matrix with themes {0} and scales {1}. Fix what looks wrong and look again.
5. run_tests with the filter `<Category>/<Name>/*`: every smoke test must pass.
6. {2}

Finish with a short summary: the files you wrote, the stories, and anything you were unsure about.
)",
      JsonList(facts.modes.themes), JsonList(ScaleWords(facts.modes)),
      NewBaselineAdvice(facts.write_allowed, facts.program), RebuildAdvice(facts));
}

std::string ReviewComponentWorkflow(const SkillFacts& facts) {
  return std::format(
      R"(# Review a component

Report what you find; do not change any files.

1. Read `dsb://conventions`, the component's docs at `dsb://components/<id>` and the schema of its args at `dsb://schema/<id>`.
2. For each of its stories (list_stories with the filter `<Category>/<Name>/*`), call get_story, then render_matrix with themes {0} and scales {1}.
3. Probe the edges with render: empty and very long text, every enum value, both ends of every range, and the states hover, pressed, focus and disabled.
4. run_tests with the filter `<Category>/<Name>/*`.

Report what you found, most severe first, each with the story, mode and args that show it and the fix you suggest:

- contract violations: props without defaults, callbacks, global state, members without docs;
- visual defects: clipping, overlap, poor contrast or misalignment, in any theme or at any scale;
- missing coverage: edge cases or states no story shows, a missing Default story, an interactive state without a story of its own;
- failing tests.
)",
      JsonList(facts.modes.themes), JsonList(ScaleWords(facts.modes)));
}

std::string VisualChangeWorkflow(const SkillFacts& facts) {
  return std::format(
      R"(# Describe how the images changed

1. Call run_tests with `{{"kinds": ["snapshot"]}}`, and a filter when the change is confined to some components.
2. For each failed case, call diff with its story and mode and study the image: the baseline on the left, the current image in the middle, the differing pixels highlighted on the right.
3. Write a change description a reviewer can follow without the images: for each changed story and mode, what moved, resized, changed colour, appeared or disappeared, where, and how many pixels differ. Group the cases that share one cause.
4. Say which changes look intended and which look like regressions, and why.

Cases with a missing baseline are new stories, not changes: list them separately. {0}
)",
      ChangedBaselineAdvice(facts.write_allowed, facts.program));
}

std::string ModesReference(const SkillFacts& facts) {
  const ModeSpace& modes = facts.modes;
  const Mode defaults{};
  return std::format(
      R"(# Modes

A mode is what a story is drawn in: theme, accent, density, locale, scale, viewport and reduced motion. The tools take it as comma-separated tokens in any order, ignoring case, such as `light,compact,150`. An axis left out keeps its default; theme, density and scale default to `{0}`, `{1}` and `{2}`.

| Axis | Values in {3} | Tokens |
|---|---|---|
| theme | {4} | the name, or `theme=<name>` |
| accent | {5} | the name, or `accent=<name>` |
| density | {6} | the name, or `density=<name>` |
| locale | {7} | the name, or `locale=<name>` |
| scale | {8}; any percent from {9} to {10} | `150` or `150%` |
| viewport | {11}; any size; `auto` fits the content | the preset, `800x600` or `auto` |
| reduced motion | off unless asked for | `reduced-motion` or `motion` |

A bare name is looked up among the themes, densities, accents and locales; when two axes share it, name the axis. render's `background` argument takes {12}.

## Matrices

render_matrix and run_tests take mode matrix expressions. Within one expression, tokens of the same axis are alternatives and different axes combine, so `dark,light,100,150` is four modes and `light,compact,125` is one. Expressions given as separate entries, or separated by `;`, are united. render_matrix's `themes`, `scales` and other list arguments add their values to every expression. One matrix holds at most {13} modes.
)",
      defaults.theme, defaults.density, defaults.scale_percent, facts.program, Quoted(modes.themes),
      Quoted(modes.accents), Quoted(modes.densities), Quoted(modes.locales),
      Quoted(ScaleWords(modes)), kMinScalePercent, kMaxScalePercent, ViewportWords(modes),
      Quoted(modes.backgrounds), kMaxModeMatrixSize);
}

}  // namespace dsb::mcp_tools
