#include "panels/canvas_panel.h"

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/core/component.h"

#include "canvas_panel_fixture.h"
#include "support/golden_image.h"
#include "support/sample_components.h"

namespace dsb::app_ui {
namespace {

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

TEST_F(CanvasPanelTest, CopiesASelectedValueOutOfTheFocusedCanvas) {
  {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<sample::BadgeProps> field{
        .title = "Test/Amount", .render = [](sample::BadgeProps&, Ctx&) {
          auto value = std::to_array("12345,67");
          ImGui::InputText("##amount", value.data(), value.size(), ImGuiInputTextFlags_ReadOnly);
        }};
  }
  Open({.story = "test-amount--default"});
  ImGui::SetClipboardText("before");
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  EXPECT_STREQ(ImGui::GetClipboardText(), "before");
  input_.Click(ImVec2(240.0F, 176.0F));
  ASSERT_TRUE(state_.canvas_has_input);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_A));
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  EXPECT_STREQ(ImGui::GetClipboardText(), "12345,67");
}

TEST_F(CanvasPanelTest, ForwardsTheCursorOnlyOverThePictureWithoutTakingKeys) {
  Open({.story = "display-status-badge--warning"});
  input_.MoveMouse(ImVec2(240.0F, 176.0F));
  EXPECT_FALSE(state_.canvas_has_input);
  EXPECT_TRUE(state_.over_story);
  EXPECT_EQ(ImGui::GetMouseCursor(), ImGuiMouseCursor_Hand);
  input_.MoveMouse(ImVec2(20.0F, 300.0F));  // on the canvas, beside the picture
  EXPECT_TRUE(ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow));
  EXPECT_FALSE(state_.over_story);
  EXPECT_EQ(ImGui::GetMouseCursor(), ImGuiMouseCursor_Arrow);
}

TEST(ShowableCursor, KeepsTheBackendsCursorsAndTurnsTheRestIntoArrow) {
  EXPECT_EQ(ShowableCursor(ImGuiMouseCursor_None), ImGuiMouseCursor_None);
  EXPECT_EQ(ShowableCursor(ImGuiMouseCursor_Hand), ImGuiMouseCursor_Hand);
  EXPECT_EQ(ShowableCursor(ImGuiMouseCursor_COUNT - 1), ImGuiMouseCursor_COUNT - 1);
  EXPECT_EQ(ShowableCursor(ImGuiMouseCursor_COUNT), ImGuiMouseCursor_Arrow);
  EXPECT_EQ(ShowableCursor(ImGuiMouseCursor_None - 1), ImGuiMouseCursor_Arrow);
}

// A story that asks for `cursor` over all of its picture and then, when `fail`, throws.
void AddCursorStory(Registry& registry, const char* title, ImGuiMouseCursor cursor, bool fail) {
  const ScopedRegistrationTarget target(registry);
  const Component<sample::BadgeProps> story{
      .title = title, .render = [cursor, fail](sample::BadgeProps&, Ctx&) {
        ImGui::Dummy(ImVec2(200.0F, 120.0F));
        ImGui::SetMouseCursor(cursor);
        if (fail) {
          throw std::runtime_error("fails after asking for a cursor");
        }
      }};
}

TEST_F(CanvasPanelTest, ShowsArrowForACursorOutOfRange) {
  AddCursorStory(stories_.Edit(), "Test/Out of range", ImGuiMouseCursor_COUNT + 7, false);
  Open({.story = "test-out-of-range--default"});
  input_.MoveMouse(ImVec2(240.0F, 176.0F));
  ASSERT_TRUE(state_.over_story);
  EXPECT_EQ(ImGui::GetMouseCursor(), ImGuiMouseCursor_Arrow);
}

TEST_F(CanvasPanelTest, ForwardsNoCursorFromAFailedStory) {
  AddCursorStory(stories_.Edit(), "Test/Failing", ImGuiMouseCursor_Hand, true);
  Open({.story = "test-failing--default"});
  ASSERT_TRUE(host_.Failure().has_value());
  input_.MoveMouse(ImVec2(240.0F, 176.0F));
  EXPECT_NE(ImGui::GetMouseCursor(), ImGuiMouseCursor_Hand);
}

TEST_F(CanvasPanelTest, AClickOnTheStoryTakesTheInputAndEscapeReleasesIt) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(ImVec2(240.0F, 176.0F));  // the centre of the canvas, under the toolbar
  EXPECT_TRUE(state_.canvas_has_input);
  input_.Press(ImGuiKey_Escape);
  EXPECT_FALSE(state_.canvas_has_input);
}

// Hidden while the story holds a key, the canvas runs none of its input, yet the story steps
// on: without the release it kept the key down, and repeated it, until shown again.
TEST_F(CanvasPanelTest, ReleasesTheStorysKeysWhenHidden) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(ImVec2(240.0F, 176.0F));
  ASSERT_TRUE(state_.canvas_has_input);
  ui_.Fixture().IO().AddKeyEvent(ImGuiKey_Backspace, true);
  input_.Frames(1);
  ASSERT_TRUE(Handed(ImGuiKey_Backspace, true));
  shown_ = false;
  input_.Frames(1);
  EXPECT_TRUE(Handed(ImGuiKey_Backspace, false));
}

TEST_F(CanvasPanelTest, AClickBesideTheStoryKeepsTheInput) {
  Open({.story = "display-status-badge--warning"});
  input_.Click(ImVec2(20.0F, 300.0F));
  EXPECT_FALSE(state_.canvas_has_input);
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

// Points inside the first and the last button of the failure card, as the last frame laid them
// out: the buttons close the card, the first at its left edge and the last before where the row
// ended.
std::pair<ImVec2, ImVec2> FailureCardButtons() {
  for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
    if (window->Active
        && std::string_view(window->Name).find("/failure_") != std::string_view::npos) {
      const ImGuiWindowTempData& row = window->DC;
      const float y = row.CursorPosPrevLine.y + (row.PrevLineSize.y * 0.5F);
      return {ImVec2(row.CursorStartPos.x + 4.0F, y),
              ImVec2(row.CursorPosPrevLine.x - ImGui::GetStyle().ItemSpacing.x - 4.0F, y)};
    }
  }
  ADD_FAILURE() << "no failure card";
  return {};
}

// The failure card's buttons: the first runs the story again from its start, the last puts the
// error on the clipboard.
TEST_F(CanvasPanelTest, TheFailureCardRestartsTheStoryAndCopiesTheError) {
  Open({.story = "layout-card--default", .mode = Mode{.scale_percent = 200}});
  ASSERT_TRUE(host_.Failure().has_value());
  const std::string error = host_.Failure().value_or(Error{}).ToString();
  const std::uint64_t generation = host_.Generation();
  input_.Click(FailureCardButtons().first);
  EXPECT_EQ(host_.Generation(), generation + 1);
  ASSERT_TRUE(host_.Failure().has_value());  // and fails again, as it did
  input_.Click(FailureCardButtons().second);
  EXPECT_STREQ(ImGui::GetClipboardText(), error.c_str());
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
