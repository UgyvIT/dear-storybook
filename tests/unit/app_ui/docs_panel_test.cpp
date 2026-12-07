#include "panels/docs_panel.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"

#include "panel_scene.h"
#include "support/golden_image.h"
#include "support/sample_components.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

using testing::PanelScene;
using DocsScene = PanelScene<DocsPanel>;

constexpr const char* kDefault = "display-status-badge--default";
constexpr const char* kWarning = "display-status-badge--warning";
constexpr const char* kLongText = "display-status-badge--long-text";

// Props without a single field, of a component whose snippet is Divider(...).
struct DividerProps {};

template <class V>
void Describe(DividerProps& /*props*/, V& /*v*/) {}

// Wide enough that the 980 px column has room on both sides, tall enough for the whole page.
constexpr int kWidth = 1080;
constexpr int kHeight = 1320;

TEST(DocsPanel, AsksTheServiceOncePerStory) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kLongText}, 10);
  EXPECT_EQ(scene.panel.Model().Loads(), 1);
  ASSERT_NE(scene.panel.Model().Page(), nullptr);
  EXPECT_EQ(scene.panel.Model().Page()->info.story.id, kLongText);
  scene.Open({.story = kWarning}, 10);
  EXPECT_EQ(scene.panel.Model().Loads(), 2);
  EXPECT_EQ(scene.panel.Model().Page()->info.story.id, kWarning);
}

TEST(DocsPanel, ListsTheComponentsStoriesAndItsProps) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning});
  const DocsPage* page = scene.panel.Model().Page();
  ASSERT_NE(page, nullptr);
  EXPECT_EQ(page->stories, (std::vector<GalleryStory>{{.id = kDefault, .name = "Default"},
                                                      {.id = kWarning, .name = "Warning"},
                                                      {.id = kLongText, .name = "Long text"}}));
  ASSERT_FALSE(page->props.empty());
  EXPECT_EQ(page->props.front().default_value, "\"Received\"")
      << "the props' own default, not the story's \"Waiting for truck\"";
}

TEST(DocsPanel, RendersOneThumbnailPerFrame) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning}, 1);
  const ThumbnailCache& thumbnails = scene.panel.Thumbnails();
  EXPECT_EQ(thumbnails.Size(), 3U);
  EXPECT_EQ(thumbnails.Queued(), 2U) << "the first frame rendered one of three";
  scene.input.Frames(1);
  EXPECT_EQ(thumbnails.Queued(), 1U);
  scene.input.Frames(1);
  EXPECT_EQ(thumbnails.Queued(), 0U);
  scene.Open({.story = kDefault}, 1);
  EXPECT_EQ(thumbnails.Size(), 3U) << "a sibling's gallery reuses the pictures";
  EXPECT_EQ(thumbnails.Queued(), 0U);
}

// The pictures are rendered for the interface size: a larger one draws them again, larger,
// rather than stretch the small ones it has.
TEST(DocsPanel, RendersTheThumbnailsAgainForAnotherInterfaceSize) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning}, 3);
  const ThumbnailCache& thumbnails = scene.panel.Thumbnails();
  ASSERT_EQ(thumbnails.Queued(), 0U);
  Tokens larger = scene.ui.Get();
  larger.scale = 1.5F;
  scene.app.tokens = &larger;
  scene.input.Frames(1);
  EXPECT_EQ(thumbnails.Size(), 6U) << "the three pictures again, at the larger side";
  EXPECT_EQ(thumbnails.Queued(), 2U) << "the frame rendered one of them";
  scene.app.tokens = &scene.ui.Get();
}

TEST(DocsPanel, OpensAStoryWhenItsCardIsPressed) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning});
  scene.input.Tab(3);  // the third card: there is nothing to focus above the gallery
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(scene.state.selected_story_id, kLongText);
}

TEST(DocsPanel, OpensAStoryWhenItsCardIsClicked) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning});
  scene.input.Tab(1);
  const dsb::testing::ItemRect card = scene.input.FocusedRect();
  scene.input.Click(ImVec2((card.min.x + card.max.x) * 0.5F, (card.min.y + card.max.y) * 0.5F));
  EXPECT_EQ(scene.state.selected_story_id, kDefault);
}

TEST(DocsPanel, CopiesTheUsageSnippetAndSaysSo) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  scene.Open({.story = kWarning});
  scene.input.Tab(4);  // past the three cards
  const float copy = scene.input.FocusedRect().max.x - scene.input.FocusedRect().min.x;
  scene.input.Press(ImGuiKey_Space);
  ASSERT_NE(scene.panel.Model().Page(), nullptr);
  EXPECT_EQ(ImGui::GetClipboardText(), scene.panel.Model().Page()->info.snippet);
  EXPECT_EQ(std::string(ImGui::GetClipboardText()),
            "StatusBadge(\"##id\", {.text = \"Waiting for truck\", .tone = Tone::Warning});\n");
  EXPECT_GT(scene.input.FocusedRect().max.x - scene.input.FocusedRect().min.x, copy)
      << "\"Copied\" is the longer word";
}

TEST(DocsPanel, ExplainsAStoryItCannotDescribe) {
  DocsScene scene(ChromeTheme::kDark, kWidth, 400);
  scene.Open({.story = "display-status-badge--gone"});
  EXPECT_EQ(scene.panel.Model().Page(), nullptr);
  const std::optional<Error>& failure = scene.panel.Model().Failure();
  ASSERT_TRUE(failure.has_value());
  EXPECT_EQ(failure.value_or(Error{}).code, ErrorCode::kNotFound);
}

// The code boxes drawn in the last frame: child windows whose name holds "##code".
int CodeBoxes() {
  int boxes = 0;
  for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
    if (window->WasActive && std::string_view(window->Name).find("##code") != std::string::npos) {
      ++boxes;
    }
  }
  return boxes;
}

// Both docs hold a code block second: drawn under one ID, they would share one child window,
// and the story's code would vanish under the component's.
TEST(DocsPanel, DrawsTheComponentsAndTheStorysDocsApart) {
  DocsScene scene(ChromeTheme::kDark, kWidth, kHeight);
  {
    const ScopedRegistrationTarget target(scene.stories.Edit());
    const Component<sample::BadgeProps> coded{
        .title = "Display/Coded badge",
        .doc = "Shows a badge.\n\n```cpp\nBadge();\n```",
        .render = [](sample::BadgeProps& /*props*/, Ctx& /*ctx*/) {},
        .stories = {{.name = "Warning",
                     .doc = "Warning tone.\n\n```cpp\nBadge(Tone::Warning);\n```"}},
    };
  }
  scene.Open({.story = "display-coded-badge--warning"}, 5);
  ASSERT_NE(scene.panel.Model().Page(), nullptr);
  EXPECT_EQ(CodeBoxes(), 2);
}

// A component with neither docs nor props: the page says so where they would be.
TEST(DocsPanel, SaysWhenAStoryHasNoDocsAndNoProps) {
  DocsScene scene(ChromeTheme::kDark, kWidth, 760);
  {
    const ScopedRegistrationTarget target(scene.stories.Edit());
    const Component<DividerProps> divider{
        .title = "Layout/Divider",
        .render = [](DividerProps& /*props*/, Ctx& /*ctx*/) { ImGui::Separator(); },
    };
  }
  scene.Open({.story = "layout-divider--default"}, 4);
  ASSERT_NE(scene.panel.Model().Page(), nullptr);
  EXPECT_TRUE(scene.panel.Model().Page()->props.empty());
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/docs_panel_bare_dark.png", scene.ui.Render()));
}

TEST(DocsPanel, ShowsAnEmptyStateWithoutAStory) {
  DocsScene scene(ChromeTheme::kDark, 560, 300);
  scene.input.Frames(3);
  EXPECT_EQ(scene.panel.Model().Loads(), 0);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/docs_panel_empty_dark.png", scene.ui.Render()));
}

class DocsPanelGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(DocsPanelGolden, ShowsTheStorysReferencePage) {
  DocsScene scene(GetParam(), kWidth, kHeight);
  scene.Open({.story = kLongText}, 6);  // three thumbnails, one a frame, and time to show them
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/docs_panel_" + std::string(ChromeThemeName(GetParam())) + ".png", scene.ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, DocsPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
