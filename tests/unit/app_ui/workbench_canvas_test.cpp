#include <optional>
#include <stdexcept>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/component.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/registry.h"

#include "shortcuts.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

// The canvas toolbar's "State" pill sits at a fixed place in the 1280 x 800 default layout
// (see workbench_dark.png); its popup lists Hover first.
constexpr ImVec2 kStatePill(760.0F, 80.0F);
constexpr ImVec2 kHoverRow(745.0F, 106.0F);
constexpr ImVec2 kStory(610.0F, 435.0F);  // the middle of the canvas, where the story is

TEST_F(WorkbenchUiTest, ForcesAStateOntoTheStoryFromTheCanvasToolbar) {
  input_.Frames(3);
  input_.Click(kStatePill);
  input_.Click(kHoverRow);
  input_.Frames(2);
  EXPECT_TRUE(workbench_.State().forced.hover);
  EXPECT_TRUE(workbench_.Story().Params().forced.hover);
}

// Several forced states must not widen the pill until the toolbar drops it: the open popup
// would go with it, and nothing else turns the states off.
TEST_F(WorkbenchUiTest, KeepsTheStatePillAndItsPopupWithSeveralStatesForced) {
  input_.Frames(3);
  input_.Click(kStatePill);
  workbench_.State().forced =
      ForcedState{.hover = true, .pressed = true, .focus = true, .disabled = true};
  input_.Frames(2);
  input_.Click(kHoverRow);  // still open: its first row turns Hover off
  input_.Frames(2);
  EXPECT_FALSE(workbench_.State().forced.hover);
  EXPECT_TRUE(workbench_.State().forced.pressed);
}

// The canvas clears the pixel readout only while it draws: hidden behind Docs, it must not leave
// the last pixel in the status bar.
TEST_F(WorkbenchUiTest, DropsThePixelReadoutWhenTheCanvasIsHidden) {
  input_.Frames(3);
  input_.MoveMouse(kStory);
  input_.Frames(2);
  ASSERT_TRUE(workbench_.State().probe.has_value());
  input_.Press(ImGuiKey_2);  // Docs
  input_.Frames(3);
  EXPECT_FALSE(workbench_.State().probe.has_value());
}

// The default story asks for the hand cursor over its picture. Out of sight, the picture is under
// the pointer no longer: the story's cursor must not stay.
TEST_F(WorkbenchUiTest, DropsTheStorysCursorWhenTheCanvasIsHidden) {
  input_.Frames(3);
  input_.MoveMouse(kStory);
  input_.Frames(2);
  ASSERT_TRUE(workbench_.State().over_story);
  ASSERT_EQ(ImGui::GetMouseCursor(), ImGuiMouseCursor_Hand);
  input_.Press(ImGuiKey_2);  // Docs
  input_.Frames(3);
  EXPECT_FALSE(workbench_.State().over_story);
  EXPECT_NE(ImGui::GetMouseCursor(), ImGuiMouseCursor_Hand);
}

// The platform sends typed text only while asked to: a text field of the story that has the keys
// must ask, as one of the workbench does, or nothing typed reaches the story.
TEST_F(WorkbenchUiTest, AsksForTypingWhileAFieldOfTheStoryHasTheKeys) {
  AddNoteStory();
  workbench_.State().selected_story_id = "inputs-note--default";
  input_.Frames(3);
  ASSERT_FALSE(workbench_.WantsKeyboard());
  input_.Click(kStory);
  input_.Frames(2);
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);
  EXPECT_TRUE(workbench_.WantsKeyboard()) << "a phone shows its keyboard";
  input_.Press(ImGuiKey_Escape);  // the canvas gives the keys back
  input_.Frames(2);
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);
}

struct MenuProps {};

template <class V>
void Describe(MenuProps& /*props*/, V& /*v*/) {}

// A button that opens a list below it, which grows the story's picture.
void DrawMenu(MenuProps& /*props*/, Ctx& /*ctx*/) {
  if (ImGui::Button("Open", ImVec2(160.0F, 60.0F))) {
    ImGui::OpenPopup("list");
  }
  if (ImGui::BeginPopup("list")) {
    ImGui::Dummy(ImVec2(240.0F, 300.0F));
    ImGui::EndPopup();
  }
}

// A button, then the button of DrawMenu: Tab after a click on the first reaches the second.
void DrawPair(MenuProps& props, Ctx& ctx) {
  ImGui::Button("A", ImVec2(160.0F, 60.0F));
  DrawMenu(props, ctx);
}

// A button with a tooltip far wider than the story.
void DrawHint(MenuProps& /*props*/, Ctx& /*ctx*/) {
  ImGui::Button("Hi", ImVec2(48.0F, 48.0F));
  ImGui::SetItemTooltip("A tooltip far wider than the button");
}

// A button that breaks the story when pressed.
void DrawFragile(MenuProps& /*props*/, Ctx& /*ctx*/) {
  if (ImGui::Button("Break", ImVec2(48.0F, 48.0F))) {
    throw std::runtime_error("pressed");
  }
}

// The story pixel under the pointer, as the status bar shows it; (-1, -1) off the story.
std::pair<int, int> Pointed(const AppState& state) {
  return state.probe ? std::pair(state.probe->x, state.probe->y) : std::pair(-1, -1);
}

class WorkbenchCanvasTest : public WorkbenchUiTest {
 protected:
  WorkbenchCanvasTest() {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<MenuProps> menu{.title = "Inputs/Menu", .render = DrawMenu};
    const Component<MenuProps> hint{.title = "Inputs/Hint", .render = DrawHint};
    const Component<MenuProps> pair{.title = "Inputs/Pair", .render = DrawPair};
    const Component<MenuProps> fragile{.title = "Inputs/Fragile", .render = DrawFragile};
  }
};

// A popup grows the picture; centred again, the story would move from under the pointer.
TEST_F(WorkbenchCanvasTest, KeepsTheStoryUnderThePointerWhenItsPopupGrowsThePicture) {
  workbench_.State().selected_story_id = "inputs-menu--default";
  input_.Frames(3);
  input_.MoveMouse(kStory);  // on the button
  input_.Frames(2);
  const std::pair<int, int> before = Pointed(workbench_.State());
  ASSERT_NE(before.first, -1);
  input_.Click(kStory);
  input_.Frames(3);
  ASSERT_GT(workbench_.Story().PictureSize().y, 300.0F) << "the list is open";
  EXPECT_EQ(Pointed(workbench_.State()), before) << "the same story pixel under the pointer";
  input_.Press(ImGuiKey_Escape);             // the canvas gives the keys back
  input_.MoveMouse(ImVec2(100.0F, 400.0F));  // and the pointer leaves: the picture is placed whole
  input_.Frames(2);
  input_.MoveMouse(kStory);
  input_.Frames(2);
  EXPECT_NE(Pointed(workbench_.State()).second, before.second);
}

// So does a tooltip, which the pointer then leaves, and which closes and opens again for ever.
TEST_F(WorkbenchCanvasTest, KeepsAHoveredStoryStillWhileItsTooltipShows) {
  workbench_.State().selected_story_id = "inputs-hint--default";
  input_.Frames(3);
  input_.MoveMouse(kStory);  // on the button
  input_.Frames(1);
  const std::pair<int, int> before = Pointed(workbench_.State());
  ASSERT_NE(before.first, -1);
  input_.Frames(60);  // past the tooltip's delay
  EXPECT_GT(workbench_.Story().PictureSize().x, 150.0F) << "the tooltip shows";
  EXPECT_EQ(Pointed(workbench_.State()), before);
}

// The story's keys are the story's alone: Tab moves the story's focus, not the workbench's along
// the canvas toolbar, and Space presses the story's button, not a toolbar one.
TEST_F(WorkbenchCanvasTest, LeavesTheToolbarAloneWhileTheStoryHasTheKeys) {
  workbench_.State().selected_story_id = "inputs-pair--default";
  input_.Frames(3);
  input_.Click(ImVec2(kStory.x, kStory.y - 34.0F));  // its first button
  input_.Frames(2);
  ASSERT_TRUE(workbench_.State().canvas_has_input);
  ASSERT_LT(workbench_.Story().PictureSize().y, 300.0F);
  const CanvasOptions before = workbench_.State().canvas;
  input_.Press(ImGuiKey_Tab);  // shows the focus on the first button, clicked
  input_.Press(ImGuiKey_Tab);  // moves it to the second
  input_.Press(ImGuiKey_Space);
  input_.Frames(2);
  EXPECT_GT(workbench_.Story().PictureSize().y, 300.0F) << "the story's list opened";
  EXPECT_TRUE(workbench_.State().canvas == before) << "the toolbar was pressed";
  EXPECT_TRUE(workbench_.State().canvas_has_input);
}

// A story that fails steps no more, and gives the keys back: the workbench's shortcuts, Restart
// story among them, work again.
TEST_F(WorkbenchCanvasTest, AStoryThatFailsGivesTheKeysBack) {
  workbench_.State().selected_story_id = "inputs-fragile--default";
  input_.Frames(3);
  input_.Click(kStory);  // on the button, which breaks the story
  input_.Frames(2);
  ASSERT_TRUE(workbench_.Story().Failure().has_value());
  EXPECT_FALSE(workbench_.State().canvas_has_input);
  input_.Press(shortcut::kRestartStory);
  input_.Frames(2);
  EXPECT_FALSE(workbench_.Story().Failure().has_value());
}

// What the workbench opens under a pointer at rest is its own picture, placed whole.
TEST_F(WorkbenchCanvasTest, PlacesAnotherStoryWholeUnderAPointerAtRest) {
  workbench_.State().selected_story_id = "inputs-hint--default";
  input_.Frames(3);
  input_.MoveMouse(kStory);
  input_.Frames(2);
  ASSERT_NE(Pointed(workbench_.State()).first, -1);
  workbench_.State().selected_story_id = "inputs-menu--default";  // as Alt+Down would
  input_.Frames(3);
  const ImVec2 picture = workbench_.Story().PictureSize();
  const std::pair<int, int> pointed = Pointed(workbench_.State());
  EXPECT_NEAR(static_cast<float>(pointed.first), picture.x * 0.5F, 16.0F) << "centred";
  EXPECT_NEAR(static_cast<float>(pointed.second), picture.y * 0.5F, 16.0F);
}

}  // namespace
}  // namespace dsb::app_ui
