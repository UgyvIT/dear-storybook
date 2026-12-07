#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "dsb/assets/icons_lucide.h"

#include "markdown/markdown_view.h"
#include "panel.h"
#include "panels/cpp_highlighter.h"
#include "panels/docs_model.h"
#include "panels/thumbnail_cache.h"

namespace dsb::app_ui {

/// The Docs panel: the open story's component as a reference page, in a centred column at most
/// 980 px wide. The component's name and path head it; its Markdown doc follows, then the
/// story's own doc under the story's name, "Props" (the props table: name, type, default,
/// constraints, description), "Stories" (a gallery of the component's stories; a click opens
/// one) and "Usage" (the story's C++ call with a Copy button that says "Copied" for a moment).
///
/// The page is fetched from the service once per story (see DocsModel). Thumbnails render one
/// per frame into a cache shared across stories and keyed by the story's mode, so opening the
/// panel never stalls and switching between a component's stories reuses them.
class DocsPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "docs"; }
  [[nodiscard]] std::string_view Title() const override { return "Docs"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kBookOpen; }
  void Draw(AppContext& app) override;

  [[nodiscard]] const DocsModel& Model() const noexcept { return model_; }
  [[nodiscard]] const ThumbnailCache& Thumbnails() const noexcept { return thumbnails_; }
  /// Thumbnails wait to be rendered, one a frame, on the panel on screen.
  [[nodiscard]] bool Busy() const { return Shown() && thumbnails_.Queued() > 0; }

  /// Frees the thumbnails' textures. A GPU texture the backend made for them goes with the GPU
  /// context: call this at shutdown, after the last frame, as for StoryHost::Release.
  void Release() { thumbnails_.Release(); }

 private:
  /// Parses the docs and colours the snippet of a page the model has just loaded.
  void Follow(const DocsPage& page);
  void DrawDescription(const Tokens& tokens, const DocsPage& page, float width) const;
  void DrawStories(AppContext& app, const DocsPage& page, const std::string& mode, float width);
  void DrawUsage(const Tokens& tokens, const DocsPage& page, float width);
  /// Renders one queued thumbnail: at most one a frame.
  void RenderThumbnail(const AppContext& app);

  DocsModel model_;
  int followed_ = 0;  ///< The model's Loads() that Follow last caught up with.
  MarkdownView component_doc_;
  MarkdownView story_doc_;
  std::vector<Token> snippet_spans_;
  ThumbnailCache thumbnails_;
  double copied_at_ = -1.0;  ///< ImGui::GetTime() of the last copy; negative: none yet.
};

}  // namespace dsb::app_ui
