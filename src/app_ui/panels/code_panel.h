#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/assets/icons_lucide.h"
#include "dsb/harness/story_session.h"
#include "dsb/services/workbench_service.h"

#include "deep_link.h"
#include "panel.h"
#include "panels/cpp_highlighter.h"

namespace dsb::app_ui {

/// What the Code panel shows for the live story, each part ready to paste somewhere else.
struct StoryCode {
  std::string snippet;  ///< The C++ call that draws the component with the live args.
  std::string args;     ///< Every live arg, as pretty JSON (what --args and MCP renders take).
  std::string link;     ///< What reopens the story as it is now: a command, or a URL on the web.

  bool operator==(const StoryCode&) const = default;
};

/// The code of `session`, the live story `story_id`: the snippet names the component's
/// function and lists the args that differ from the props' defaults; the link carries the
/// session's mode and the args the user changed from the story's own, written for `target`
/// (see FormatLink).
[[nodiscard]] StoryCode BuildStoryCode(const services::WorkbenchService& service,
                                       std::string_view story_id, harness::StorySession& session,
                                       const LinkTarget& target);

/// The Code panel: the generated C++ call for the live args with syntax colouring and line
/// numbers, then the args as JSON and the deep link, each with a "Copy" button that says
/// "Copied" for a moment after a click. It follows the controls live: edit a prop and the code
/// changes on the next frame.
class CodePanel final : public Panel {
 public:
  /// `program` is the storybook's command (WorkbenchOptions::program), the first word of the
  /// deep link; in a web page, `page_address` (WorkbenchOptions::page_address) makes the link a
  /// URL instead.
  explicit CodePanel(std::string program, std::string page_address = {})
      : target_{.program = std::move(program), .page_address = std::move(page_address)} {}

  [[nodiscard]] std::string_view Id() const override { return "code"; }
  [[nodiscard]] std::string_view Title() const override { return "Code"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kCodeXml; }
  void Draw(AppContext& app) override;

 private:
  /// Which copy button was clicked last.
  enum class Part { kNone, kSnippet, kArgs, kLink };

  void Update(StoryCode code);
  /// A section's caption and copy button; copies `text` on a click.
  void Header(const Tokens& tokens, std::string_view caption, Part part, const std::string& text);

  LinkTarget target_;
  StoryCode code_;
  std::vector<Token> snippet_spans_;
  std::vector<Token> args_spans_;
  Part copied_ = Part::kNone;
  double copied_at_ = 0.0;  ///< ImGui::GetTime() of the last copy.
};

}  // namespace dsb::app_ui
