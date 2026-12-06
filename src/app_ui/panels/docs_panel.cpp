#include "panels/docs_panel.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>

#include <imgui.h>

#include "dsb/core/mode_parser.h"

#include "panels/code_block.h"
#include "panels/docs_sections.h"
#include "panels/props_table.h"
#include "panels/story_gallery.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kMaxWidth = 980.0F;       // the column: long lines are hard to read
constexpr float kTopPadding = 8.0F;       // besides the window's, so the title has room to breathe
constexpr float kDescriptionGap = 26.0F;  // between the path and the docs
constexpr float kStoryDocGap = 30.0F;     // above the story's own doc
constexpr float kBottomGap = 30.0F;       // below the last section, so it does not touch the edge
constexpr double kCopiedSeconds = 1.5;    // how long the copy button says "Copied"

// Indents everything drawn while it lives; ImGui::Indent(0) would indent by the default.
class IndentScope {
 public:
  explicit IndentScope(float offset) : offset_(offset) {
    if (offset_ > 0.0F) {
      ImGui::Indent(offset_);
    }
  }
  IndentScope(const IndentScope&) = delete;
  IndentScope& operator=(const IndentScope&) = delete;
  IndentScope(IndentScope&&) = delete;
  IndentScope& operator=(IndentScope&&) = delete;
  ~IndentScope() {
    if (offset_ > 0.0F) {
      ImGui::Unindent(offset_);
    }
  }

 private:
  float offset_;
};

void ShowFailure(const Tokens& tokens, const Error& error) {
  static_cast<void>(EmptyState(tokens, {.icon = icons::kTriangleAlert,
                                        .title = "This story has no docs page",
                                        .body = error.message}));
}

}  // namespace

void DocsPanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  model_.Show(*app.service, app.story->Params().story);
  if (model_.StoryId().empty()) {
    static_cast<void>(
        EmptyState(tokens, {.icon = icons::kBookOpen,
                            .title = "No story selected",
                            .body = "Pick a story in the sidebar to read its docs."}));
    return;
  }
  const DocsPage* page = model_.Page();
  if (page == nullptr) {
    ShowFailure(tokens, model_.Failure().value_or(Error{}));
    return;
  }
  Follow(*page);
  const std::string mode = FormatMode(app.story->Params().mode, app.service->Modes());
  const float available = ImGui::GetContentRegionAvail().x;
  const float width = std::min(available, tokens.Px(kMaxWidth));
  {
    const IndentScope column(std::floor((available - width) * 0.5F));
    // Plain text, such as the path, in the smallest prose size; the rest sets its own.
    const FontScope prose(tokens.fonts.regular, prose_size::kSmall);
    ImGui::Dummy(ImVec2(0.0F, tokens.Px(kTopPadding)));
    DocsTitle(tokens, page->info);
    DocsGap(tokens, kDescriptionGap);
    DrawDescription(tokens, *page, width);
    DocsSection(tokens, "Props");
    PropsTable(tokens, page->props, width);
    DrawStories(app, *page, mode, width);
    DrawUsage(tokens, *page, width);
    DocsGap(tokens, kBottomGap);
  }
  RenderThumbnail(app);
}

void DocsPanel::Follow(const DocsPage& page) {
  if (followed_ == model_.Loads()) {
    return;
  }
  followed_ = model_.Loads();
  component_doc_.SetSource(page.info.component.doc);
  story_doc_.SetSource(page.info.doc);
  snippet_spans_ = HighlightCpp(page.info.snippet);
}

void DocsPanel::DrawDescription(const Tokens& tokens, const DocsPage& page, float width) const {
  if (component_doc_.Empty() && story_doc_.Empty()) {
    Text(tokens, "This story has no docs.", TextTone::kMuted);
    return;
  }
  if (!component_doc_.Empty()) {
    const IdScope id("component-doc");
    component_doc_.Draw(tokens, width);
  }
  if (!story_doc_.Empty()) {
    if (!component_doc_.Empty()) {
      DocsGap(tokens, kStoryDocGap);
    }
    Heading(tokens, page.info.story.name, 3);
    const IdScope id("story-doc");
    story_doc_.Draw(tokens, width);
  }
}

void DocsPanel::DrawStories(AppContext& app, const DocsPage& page, const std::string& mode,
                            float width) {
  DocsSection(*app.tokens, "Stories");
  const std::optional<std::string> clicked =
      StoryGallery(*app.tokens, page.stories, model_.StoryId(), mode, thumbnails_, width);
  if (clicked) {
    app.state->selected_story_id = *clicked;
  }
}

void DocsPanel::DrawUsage(const Tokens& tokens, const DocsPage& page, float width) {
  const bool copied = copied_at_ >= 0.0 && ImGui::GetTime() - copied_at_ < kCopiedSeconds;
  if (DocsSectionWithCopy(tokens, "Usage", copied, width)) {
    ImGui::SetClipboardText(page.info.snippet.c_str());
    copied_at_ = ImGui::GetTime();
  }
  CodeBlock(tokens, "##usage", page.info.snippet, snippet_spans_, {.width = width});
}

void DocsPanel::RenderThumbnail(const AppContext& app) {
  const services::WorkbenchService& service = *app.service;
  const int side = ThumbnailSide(*app.tokens);
  static_cast<void>(thumbnails_.RenderNext(
      [&service, side](const std::string& story, const std::string& story_mode) -> Expected<Image> {
        Expected<services::RenderResult> rendered =
            service.Render({.story = story, .mode = story_mode, .max_image_side = side});
        if (!rendered) {
          return Unexpected(std::move(rendered).error());
        }
        return std::move(rendered->image);
      }));
}

}  // namespace dsb::app_ui
