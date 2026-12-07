#include <optional>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/component.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/registry.h"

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

// A popup grows the picture; centred again, the story would move from under the pointer.
TEST_F(WorkbenchUiTest, KeepsTheStoryUnderThePointerWhenItsPopupGrowsThePicture) {
  {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<MenuProps> menu{.title = "Inputs/Menu", .render = DrawMenu};
  }
  workbench_.State().selected_story_id = "inputs-menu--default";
  // The story pixel under the pointer, as the status bar shows it; (-1, -1) off the story.
  const auto pointed = [this] {
    const std::optional<CanvasProbe>& probe = workbench_.State().probe;
    return probe ? std::pair(probe->x, probe->y) : std::pair(-1, -1);
  };
  input_.Frames(3);
  input_.MoveMouse(kStory);  // on the button
  input_.Frames(2);
  const std::pair<int, int> before = pointed();
  ASSERT_NE(before.first, -1);
  input_.Click(kStory);
  input_.Frames(3);
  ASSERT_GT(workbench_.Story().PictureSize().y, 300.0F) << "the list is open";
  EXPECT_EQ(pointed(), before) << "the same story pixel under the pointer";
  input_.Press(ImGuiKey_Escape);  // the canvas gives the keys back: the picture is centred whole
  input_.Frames(2);
  const std::pair<int, int> released = pointed();
  ASSERT_NE(released.first, -1);
  EXPECT_NE(released.second, before.second);
}

}  // namespace
}  // namespace dsb::app_ui
