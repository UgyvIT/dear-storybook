#include "panels/canvas_panel.h"

#include <cstdint>
#include <string>
#include <utility>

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

// The toolbar's buttons, where canvas_dark.png shows them.
TEST_F(CanvasPanelTest, TheToolbarButtonsChangeTheView) {
  Open({.story = "display-status-badge--warning"});
  const ImVec2 zoom_in(120.0F, 16.0F);
  input_.Click(zoom_in);  // from the fitted 100%
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.25F);
  input_.Click(zoom_in);  // still there, though the label went from "Fit · 100%" to "125%"
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.5F);
  input_.Click(ImVec2(20.0F, 16.0F));  // zoom out
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.25F);
  input_.Click(ImVec2(152.0F, 16.0F));  // fit
  EXPECT_TRUE(state_.canvas.fit);
  input_.Click(ImVec2(178.0F, 16.0F));  // actual size
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.0F);
  const CanvasOptions before = state_.canvas;
  input_.Click(ImVec2(214.0F, 16.0F));  // rulers
  input_.Click(ImVec2(240.0F, 16.0F));  // grid
  input_.Click(ImVec2(266.0F, 16.0F));  // frame
  EXPECT_NE(state_.canvas.rulers, before.rulers);
  EXPECT_NE(state_.canvas.grid, before.grid);
  EXPECT_NE(state_.canvas.frame, before.frame);
  const std::uint64_t generation = host_.Generation();
  input_.Click(ImVec2(460.0F, 16.0F));  // restart
  EXPECT_GT(host_.Generation(), generation);
}

// The story pixel under the pointer, as the status bar shows it; (-1, -1) off the story.
std::pair<int, int> Pointed(const AppState& state) {
  return state.probe ? std::pair(state.probe->x, state.probe->y) : std::pair(-1, -1);
}

// One notch of the wheel, up for a positive `wheel`, with Ctrl held.
void CtrlWheel(ScriptedInput& input, float wheel) {
  ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
  ImGui::GetIO().AddMouseWheelEvent(0.0F, wheel);
  input.Frames(2);
  ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
  input.Frames(2);
}

constexpr ImVec2 kOnTheBadge(200.0F, 180.0F);  // 40 pixels left of its centre

// Ctrl+wheel zooms at the pointer: the story pixel under it stays there.
TEST_F(CanvasPanelTest, CtrlWheelZoomsAtThePointer) {
  Open({.story = "display-status-badge--warning"});
  input_.MoveMouse(kOnTheBadge);
  const std::pair<int, int> before = Pointed(state_);
  ASSERT_NE(before.first, -1);
  CtrlWheel(input_, 1.0F);
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.25F);
  // Within a pixel: the layout rounds the story's place to whole screen pixels. Zoomed at the
  // centre instead, the pixel under the pointer would move by 8.
  const std::pair<int, int> after = Pointed(state_);
  EXPECT_NEAR(after.first, before.first, 1);
  EXPECT_NEAR(after.second, before.second, 1);
  CtrlWheel(input_, -1.0F);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.0F);
}

// While the story has the keys, the wheel is the story's.
TEST_F(CanvasPanelTest, CtrlWheelLeavesTheZoomWhileTheStoryHasTheKeys) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(kOnTheBadge);
  ASSERT_TRUE(state_.canvas_has_input);
  CtrlWheel(input_, 1.0F);
  EXPECT_TRUE(state_.canvas.fit);
}

TEST_F(CanvasPanelTest, TwoFingersZoomAroundTheirCentreAndCarryTheStory) {
  Open({.story = "display-status-badge--warning"});
  const ImVec2 centre(240.0F, 176.0F);  // the story's centre
  state_.canvas_has_input = true;       // as the first finger's press left it
  state_.pinch = PinchStep{.start = centre, .from = centre, .to = centre, .scale = 2.0F};
  input_.Frames(1);
  state_.pinch.reset();
  EXPECT_FALSE(state_.canvas_has_input);
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 2.0F);  // fitted, the badge showed at 100%
  const ImVec2 pan = state_.canvas.pan;
  state_.pinch = PinchStep{.start = centre, .from = centre, .to = ImVec2(250.0F, 166.0F)};
  input_.Frames(1);
  state_.pinch.reset();
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 2.0F);
  EXPECT_FLOAT_EQ(state_.canvas.pan.x, pan.x + 10.0F);
  EXPECT_FLOAT_EQ(state_.canvas.pan.y, pan.y - 10.0F);
}

TEST_F(CanvasPanelTest, APinchThatBeganElsewhereLeavesTheCanvasAlone) {
  Open({.story = "display-status-badge--warning"});
  state_.pinch = PinchStep{.start = ImVec2(240.0F, 10.0F),  // on the toolbar
                           .from = ImVec2(240.0F, 176.0F),
                           .to = ImVec2(240.0F, 176.0F),
                           .scale = 2.0F};
  input_.Frames(1);
  EXPECT_TRUE(state_.canvas.fit);
}

TEST_F(CanvasPanelTest, ADragBesideTheStoryPansIt) {
  Open({.story = "display-status-badge--warning"});
  const ImVec2 beside(60.0F, 280.0F);
  input_.MoveMouse(beside);
  ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
  input_.Frames(2);
  input_.MoveMouse(ImVec2(beside.x + 30.0F, beside.y - 20.0F));
  ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, false);
  input_.Frames(2);
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.pan.x, 30.0F);
  EXPECT_FLOAT_EQ(state_.canvas.pan.y, -20.0F);
  EXPECT_FALSE(state_.canvas_has_input);
}

TEST_F(CanvasPanelTest, ADoubleClickBesideTheStoryTogglesFit) {
  Open({.story = "display-status-badge--warning"});
  state_.canvas = CanvasOptions{.zoom = 3.0F, .fit = false, .pan = ImVec2(40.0F, 0.0F)};
  input_.Frames(2);
  const ImVec2 beside(20.0F, 300.0F);
  input_.Click(beside);
  input_.Click(beside);
  EXPECT_TRUE(state_.canvas.fit);
  input_.Frames(60);  // a second: past the double-click time
  input_.Click(beside);
  EXPECT_TRUE(state_.canvas.fit);  // one click leaves it
  input_.Click(beside);
  EXPECT_FALSE(state_.canvas.fit);
  EXPECT_FLOAT_EQ(state_.canvas.zoom, 1.0F);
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

// Zoomed in, a transparent story's checkerboard is drawn only where the canvas shows it: over the
// whole story it grows with the square of the zoom, past the 65536 vertices a web build's 16-bit
// indices reach.
TEST_F(CanvasPanelTest, DrawsTheCheckerboardOnlyWhereItShows) {
  Open({.story = "display-status-badge--warning", .background = "transparent"});
  state_.canvas = CanvasOptions{.zoom = 16.0F, .fit = false};
  input_.Frames(3);
  ASSERT_NE(ImGui::GetDrawData(), nullptr);
  EXPECT_LT(ImGui::GetDrawData()->TotalVtxCount, 15000);  // about 36000 over the whole story
}

TEST_F(CanvasPanelTest, AFailedStoryCanBeRestarted) {
  Open({.story = "layout-card--default", .mode = Mode{.scale_percent = 200}});
  ASSERT_TRUE(host_.Failure().has_value());
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/canvas_failure_dark.png", ui_.Render()));
}

// What failed is the story, its mode or its props, which a restart would only fail on again.
TEST_F(CanvasPanelTest, AStoryThatDidNotOpenOffersNoRestart) {
  Open({.story = "display-status-badge--missing"});
  ASSERT_TRUE(host_.Failure().has_value());
  ASSERT_EQ(host_.Session(), nullptr);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/canvas_open_failure_dark.png", ui_.Render()));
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
