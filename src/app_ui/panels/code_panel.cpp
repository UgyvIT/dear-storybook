#include "panels/code_panel.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/base/json.h"
#include "dsb/core/mode_parser.h"
#include "dsb/describe/cpp_snippet.h"
#include "dsb/describe/json_codec.h"

#include "deep_link.h"
#include "panels/code_block.h"
#include "widgets/button.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr double kCopiedSeconds = 1.5;  // how long a copy button says "Copied"
constexpr float kSectionGap = 12.0F;    // above a section's caption, besides the item spacing

std::string ComponentFunction(const Registry& registry, std::string_view story_id) {
  const StoryEntry* story = registry.FindStory(story_id);
  if (story == nullptr || story->component == nullptr) {
    return {};  // the snippet derives the name from the props type
  }
  return story->component->function;
}

}  // namespace

StoryCode BuildStoryCode(const services::WorkbenchService& service, std::string_view story_id,
                         harness::StorySession& session, const LinkTarget& target) {
  ArgsInstance& args = session.Args();
  const describe::FieldTree current = args.Reflect();
  StoryCode code;
  code.snippet =
      describe::BuildCppSnippet(current, args.ReflectDefaults(),
                                {.function = ComponentFunction(service.Stories(), story_id)});
  code.args = DumpJsonPretty(describe::ToJson(current));
  const DeepLink link{.story = std::string(story_id),
                      .mode = FormatMode(session.CurrentMode(), service.Modes()),
                      .args = describe::ToJsonDiff(current, args.ReflectInitial())};
  code.link = FormatLink(link, target);
  return code;
}

void CodePanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  harness::StorySession* session = app.story->Session();
  if (session == nullptr) {
    static_cast<void>(EmptyState(tokens, {.icon = icons::kCodeXml,
                                          .title = "No story selected",
                                          .body = "Pick a story in the sidebar to see its code."}));
    return;
  }
  Update(BuildStoryCode(*app.service, app.story->Params().story, *session, target_));
  Header(tokens, "C++", Part::kSnippet, code_.snippet);
  CodeBlock(tokens, "##snippet", code_.snippet, snippet_spans_, {.line_numbers = true});
  ImGui::Dummy(ImVec2(0.0F, tokens.Px(kSectionGap)));
  Header(tokens, "Args", Part::kArgs, code_.args);
  CodeBlock(tokens, "##args", code_.args, args_spans_);
  ImGui::Dummy(ImVec2(0.0F, tokens.Px(kSectionGap)));
  Header(tokens, "Link", Part::kLink, code_.link);
  CodeBlock(tokens, "##link", code_.link, {}, {.wrap = true});
}

void CodePanel::Update(StoryCode code) {
  // Highlighting only when the text changed: the code is rebuilt every frame, edited rarely.
  if (code.snippet != code_.snippet) {
    snippet_spans_ = HighlightCpp(code.snippet);
  }
  if (code.args != code_.args) {
    args_spans_ = HighlightJson(code.args);
  }
  code_ = std::move(code);
}

void CodePanel::Header(const Tokens& tokens, std::string_view caption, Part part,
                       const std::string& text) {
  const bool copied = copied_ == part && ImGui::GetTime() - copied_at_ < kCopiedSeconds;
  const char32_t icon = copied ? icons::kCheck : icons::kCopy;
  const std::string word = copied ? "Copied" : "Copy";
  // The caption, in the tab's prose type, and the button share a line, centred on each other.
  const float top = ImGui::GetCursorPosY();
  const float button = ImGui::GetFrameHeight();
  const float caption_height = tokens.Px(prose_size::kSmall);  // the font size is the line
  const float line = std::max(caption_height, button);
  {
    const FontScope font(tokens.fonts.semibold, prose_size::kSmall);
    ImGui::SetCursorPosY(top + std::round((line - ImGui::GetTextLineHeight()) * 0.5F));
    Text(tokens, caption, TextTone::kSecondary);
  }
  ImGui::SameLine();
  ImGui::SetCursorPosY(top + std::round((line - button) * 0.5F));
  // Right-aligned: the width of what Button shows, the icon, a space and the word.
  const std::string shown = assets::IconUtf8(icon) + " " + word;
  const float width =
      ImGui::CalcTextSize(shown.c_str()).x + (2.0F * ImGui::GetStyle().FramePadding.x);
  ImGui::SetCursorPosX(ImGui::GetCursorPosX()
                       + std::max(0.0F, ImGui::GetContentRegionAvail().x - width));
  const IdScope id(static_cast<int>(part));
  // "###" keeps the button's id while its word changes.
  if (Button(tokens, word + "###copy", ButtonKind::kGhost, icon)) {
    ImGui::SetClipboardText(text.c_str());
    copied_ = part;
    copied_at_ = ImGui::GetTime();
  }
}

}  // namespace dsb::app_ui
