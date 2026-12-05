#include "panels/canvas_panel.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/services/workbench_service.h"

#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

TEST(CanvasCaption, NamesTheViewport) {
  EXPECT_EQ(CanvasCaption({.width = 390, .height = 844, .preset = "phone"}, ImVec2()),
            "390 x 844 · Phone");
  EXPECT_EQ(CanvasCaption({.width = 800, .height = 600}, ImVec2()), "800 x 600");
  EXPECT_EQ(CanvasCaption({}, ImVec2(212.0F, 48.0F)), "auto · 212 x 48");
}

TEST(ZoomLabel, SaysWhenTheImageIsFitted) {
  EXPECT_EQ(ZoomLabel(true, 0.5F), "Fit · 50%");
  EXPECT_EQ(ZoomLabel(false, 1.25F), "125%");
}

// The canvas, edgeless as the workbench draws it, over the fixture storybook.
class CanvasPanelTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit CanvasPanelTest(ChromeTheme theme = ChromeTheme::kDark)
      : ui_(theme, 480, 320),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        host_(service_),
        input_(ui_.Fixture(), [this] { DrawFrame(); }) {}

  void DrawFrame() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2());
    UiHarness::InPanel([this] {
      AppContext app{.state = &state_,
                     .service = &service_,
                     .story = &host_,
                     .commands = &commands_,
                     .tokens = &ui_.Get()};
      panel_.Draw(app);
    })();
    ImGui::PopStyleVar();
    host_.Tick(panel_.TakeInput());
  }

  void Open(const services::SessionParams& params) {
    host_.Open(params);
    input_.Frames(3);
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;
  AppState state_;
  CommandRegistry commands_;
  CanvasPanel panel_;
  ScriptedInput input_;
};

TEST_F(CanvasPanelTest, AClickOnTheStoryTakesTheInputAndEscapeReleasesIt) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(ImVec2(240.0F, 176.0F));  // the centre of the canvas, under the toolbar
  EXPECT_TRUE(state_.canvas_has_input);
  input_.Press(ImGuiKey_Escape);
  EXPECT_FALSE(state_.canvas_has_input);
}

TEST_F(CanvasPanelTest, AClickBesideTheStoryKeepsTheInput) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(ImVec2(20.0F, 300.0F));
  EXPECT_FALSE(state_.canvas_has_input);
}

TEST_F(CanvasPanelTest, ZoomsFromWhatIsShown) {
  Open({.story = "display-status-badge--warning"});
  panel_.ZoomIn(state_);
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.25F);
  CanvasPanel::Fit(state_);
  EXPECT_TRUE(state_.canvas.fit);
}

TEST_F(CanvasPanelTest, RendersTheStorySharpWhenZoomedIn) {
  Open({.story = "display-status-badge--warning"});
  state_.canvas = CanvasOptions{.zoom = 3.0F, .fit = false};
  input_.Frames(3);  // the density follows the zoom one frame later
  const ImVec2 picture = host_.PictureSize();
  EXPECT_FLOAT_EQ(host_.Texture().Size().x, 3.0F * picture.x);
  EXPECT_FLOAT_EQ(host_.Texture().Size().y, 3.0F * picture.y);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/canvas_zoomed_dark.png", ui_.Render()));
}

TEST_F(CanvasPanelTest, AFailedStoryCanBeRestarted) {
  Open({.story = "layout-card--default", .mode = Mode{.scale_percent = 200}});
  ASSERT_TRUE(host_.Failure().has_value());
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/canvas_failure_dark.png", ui_.Render()));
}

class CanvasPanelGolden : public CanvasPanelTest {
 protected:
  CanvasPanelGolden() : CanvasPanelTest(GetParam()) {}
};

TEST_P(CanvasPanelGolden, ShowsTheStoryInItsFrame) {
  Open({.story = "display-status-badge--warning"});
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/canvas_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

TEST_P(CanvasPanelGolden, ShowsAnEmptyStateWithoutAStory) {
  input_.Frames(3);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/canvas_empty_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CanvasPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
