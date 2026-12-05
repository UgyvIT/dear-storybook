#pragma once

// The words of the storybook's prompts, apart from the code that checks their arguments, so
// that they can be read and reviewed as text.

#include <string>
#include <string_view>
#include <vector>

namespace dsb::mcp_tools {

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
};

/// What review_component is written from.
struct ReviewFacts {
  std::string id{};
  std::string title{};
  std::vector<std::string> stories{};  ///< Story ids.
  std::string docs{};                  ///< The component's Markdown docs.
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
