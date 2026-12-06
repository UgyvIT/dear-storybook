#pragma once

// The words of the storybook's prompts, apart from the code that checks their arguments, so
// that they can be read and reviewed as text; and the pieces the skill's workflows share with
// them.

#include <string>
#include <string_view>
#include <vector>

#include "dsb/core/mode.h"

namespace dsb::mcp_tools {

/// The edges a component's stories cover and a review probes.
inline constexpr std::string_view kEdgeCases =
    "empty and very long text, every enum value, both ends of every range";

/// What a review reports, and in which order.
inline constexpr std::string_view kReviewReport =
    R"(Report what you found, most severe first, each with the story, mode and args that show it and the fix you suggest:

- contract violations: props without defaults, callbacks, global state, members without docs;
- visual defects: clipping, overlap, poor contrast or misalignment, in any theme or at any scale;
- missing coverage: edge cases or states no story shows, a missing Default story, an interactive state without a story of its own;
- failing tests.)";

/// A JSON array of strings, as a tool argument: ["a", "b"].
[[nodiscard]] std::string JsonList(const std::vector<std::string>& words);
/// The scales of `modes` as mode words: "100", "150".
[[nodiscard]] std::vector<std::string> ScaleWords(const ModeSpace& modes);
/// "render_matrix with themes [...] and scales [...]": every theme and scale of `modes`, the
/// storybook's own.
[[nodiscard]] std::string RenderMatrixCall(const ModeSpace& modes);

/// What new_component is written from.
struct NewComponentFacts {
  std::string title{};                    ///< "Display/Status badge".
  std::string category{};                 ///< "Display".
  std::string name{};                     ///< "Status badge".
  std::string description{};              ///< What the user wants it for.
  std::vector<std::string> neighbours{};  ///< Ids of the components already in the category.
  std::vector<std::string> categories{};  ///< Every category in use.
  bool write_allowed = false;             ///< accept_baseline is offered.
  std::string program{};                  ///< The storybook's command.
  ModeSpace modes{};                      ///< The storybook's mode values, to look at it in.
};

/// What review_component is written from.
struct ReviewFacts {
  std::string id{};
  std::string title{};
  std::vector<std::string> stories{};  ///< Story ids.
  std::string docs{};                  ///< The component's Markdown docs.
  ModeSpace modes{};                   ///< The storybook's mode values, to look at it in.
};

/// What describe_visual_change is written from.
struct VisualChangeFacts {
  std::string filter{};  ///< Empty: every story.
  bool write_allowed = false;
  std::string program{};  ///< The storybook's command.
};

/// What to do about the snapshot tests of new stories, which have no baselines yet.
[[nodiscard]] std::string NewBaselineAdvice(bool write_allowed, std::string_view program);
/// What to do about changed baselines: accept them only once the user confirms, or leave them
/// to the user.
[[nodiscard]] std::string ChangedBaselineAdvice(bool write_allowed, std::string_view program);

[[nodiscard]] std::string NewComponentText(const NewComponentFacts& facts);
[[nodiscard]] std::string ReviewComponentText(const ReviewFacts& facts);
[[nodiscard]] std::string VisualChangeText(const VisualChangeFacts& facts);

}  // namespace dsb::mcp_tools
