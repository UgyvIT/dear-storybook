#include "panels/canvas_panel.h"

#include <algorithm>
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

// Stories that copy: "nag" on every frame; "from the button" when their button, which fills
// the picture, is pressed; and from a field holding "12345,67", editable, read-only or masked.
void AddClipboardStories(Registry& registry) {
  const ScopedRegistrationTarget target(registry);
  const Component<sample::BadgeProps> nagger{.title = "Test/Nagger",
                                             .render = [](sample::BadgeProps&, Ctx&) {
                                               ImGui::Dummy(ImVec2(200.0F, 120.0F));
                                               ImGui::SetClipboardText("nag");
                                             }};
  const Component<sample::BadgeProps> button{.title = "Test/Copy button",
                                             .render = [](sample::BadgeProps&, Ctx&) {
                                               if (ImGui::Button("Copy", ImVec2(200.0F, 120.0F))) {
                                                 ImGui::SetClipboardText("from the button");
                                               }
                                             }};
  const auto field = [](ImGuiInputTextFlags flags) {
    return [flags](sample::BadgeProps&, Ctx&) {
      static std::array<char, 16> value{};
      if (ImGui::IsWindowAppearing()) {
        value = {};
        std::ranges::copy(std::string_view("12345,67"), value.begin());
      }
      ImGui::InputText("##amount", value.data(), value.size(), flags);
    };
  };
  const Component<sample::BadgeProps> editable{.title = "Test/Editable",
                                               .render = field(ImGuiInputTextFlags_None)};
  const Component<sample::BadgeProps> read_only{.title = "Test/Amount",
                                                .render = field(ImGuiInputTextFlags_ReadOnly)};
  const Component<sample::BadgeProps> masked{.title = "Test/Masked",
                                             .render = field(ImGuiInputTextFlags_Password)};
}

constexpr ImVec2 kPictureCentre(240.0F, 176.0F);  // the centre of the canvas, under the toolbar

TEST_F(CanvasPanelTest, CopiesASelectedValueOutOfTheFocusedCanvas) {
  AddClipboardStories(stories_.Edit());
  Open({.story = "test-amount--default"});
  ImGui::SetClipboardText("before");
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  EXPECT_STREQ(ImGui::GetClipboardText(), "before");
  input_.Click(kPictureCentre);
  ASSERT_TRUE(state_.canvas_has_input);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_A));
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  EXPECT_STREQ(ImGui::GetClipboardText(), "12345,67");
  ImGui::SetClipboardText("other");
  input_.Press(ImGuiKey_Enter);  // an activation in which the story copied nothing
  EXPECT_STREQ(ImGui::GetClipboardText(), "other");
}

TEST_F(CanvasPanelTest, ExportsEveryCopyAndCutChord) {
  AddClipboardStories(stories_.Edit());
  for (const ImGuiKeyChord chord :
       {dsb::testing::WithCtrl(ImGuiKey_C), dsb::testing::WithCtrl(ImGuiKey_X),
        dsb::testing::WithCtrl(ImGuiKey_Insert), dsb::testing::WithShift(ImGuiKey_Delete)}) {
    SCOPED_TRACE(chord);
    Open({.story = "test-editable--default"});
    ImGui::SetClipboardText("before");
    input_.Click(kPictureCentre);
    ASSERT_TRUE(state_.canvas_has_input);
    input_.Press(dsb::testing::WithCtrl(ImGuiKey_A));
    input_.Press(chord);
    EXPECT_STREQ(ImGui::GetClipboardText(), "12345,67");
  }
}

TEST_F(CanvasPanelTest, ExportsNothingFromAMaskedField) {
  AddClipboardStories(stories_.Edit());
  Open({.story = "test-masked--default"});
  ImGui::SetClipboardText("before");
  input_.Click(kPictureCentre);
  ASSERT_TRUE(state_.canvas_has_input);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_A));
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_X));
  EXPECT_STREQ(ImGui::GetClipboardText(), "before");
}

TEST_F(CanvasPanelTest, ExportsNoCopyWhileTheCanvasHasNoKeys) {
  AddClipboardStories(stories_.Edit());
  Open({.story = "test-nagger--default"});
  ImGui::SetClipboardText("before");
  input_.MoveMouse(kPictureCentre);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_C));
  input_.Press(ImGuiKey_Enter);
  ASSERT_FALSE(state_.canvas_has_input);
  EXPECT_STREQ(ImGui::GetClipboardText(), "before");
}

TEST_F(CanvasPanelTest, ExportsAStorysCopyOnlyInAFrameTheUserActivated) {
  AddClipboardStories(stories_.Edit());
  Open({.story = "test-nagger--default"});
  input_.Click(kPictureCentre);
  ASSERT_TRUE(state_.canvas_has_input);
  ImGui::SetClipboardText("other");
  input_.Frames(3);
  input_.MoveMouse(ImVec2(250.0F, 180.0F));
  EXPECT_STREQ(ImGui::GetClipboardText(), "other") << "the story copies on every frame";
  input_.Press(ImGuiKey_Space);
  EXPECT_STREQ(ImGui::GetClipboardText(), "nag");
}

TEST_F(CanvasPanelTest, ExportsTheCopyOfTheStorysOwnButton) {
  AddClipboardStories(stories_.Edit());
  Open({.story = "test-copy-button--default"});
  ImGui::SetClipboardText("before");
  input_.Click(kPictureCentre);  // takes the input
  input_.Click(kPictureCentre);
  EXPECT_STREQ(ImGui::GetClipboardText(), "from the button");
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
