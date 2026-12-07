#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/app_ui/touch_point.h"

#include "compact_fixture.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

using Phase = TouchPoint::Phase;

// When a phone's on-screen keyboard may open: a tap that leaves a text field waiting for keys.
// The page asks while it handles the tap, so the finger is still down for the workbench.
class TouchKeyboardTest : public CompactShellTest {
 protected:
  // The Controls view of the Warning badge, sized for a finger.
  void ShowControls() {
    workbench_.State().selected_story_id = "display-status-badge--warning";
    workbench_.State().compact_view = "controls";
    workbench_.State().touch = true;
    input_.Frames(4);
  }

  // The middle of the first control's field: the badge's "text", a text field.
  static ImVec2 TextField() {
    const ImGuiWindow* view = ImGui::FindWindowByName("##compact-controls");
    const float row = metrics::kTouchTarget;
    return {view->Pos.x + (view->Size.x * 0.75F),
            view->Pos.y + view->WindowPadding.y + (row * 0.5F)};
  }

  // TextField in the docked Controls panel of a wide window.
  static ImVec2 DockedTextField() {
    const ImGuiWindow* panel = ImGui::FindWindowByName("###controls");
    return {panel->Pos.x + (panel->Size.x * 0.75F),
            panel->ContentRegionRect.Min.y + (metrics::kTouchTarget * 0.5F)};
  }

  void Finger(Phase phase, ImVec2 at) {
    workbench_.Touch({.phase = phase, .finger = 1, .x = at.x, .y = at.y, .time = time_});
    time_ += 0.1;  // slowly: no fling
    input_.Frames(3);
  }

  double time_ = 1.0;
};

TEST_F(TouchKeyboardTest, ATapOnATextFieldAsksForTheKeyboard) {
  ShowControls();
  EXPECT_FALSE(workbench_.WantsKeyboard());
  Finger(Phase::kDown, TextField());  // three frames: the field has the keys
  EXPECT_TRUE(workbench_.WantsKeyboard()) << "while the page handles the tap";
  Finger(Phase::kUp, TextField());
  EXPECT_TRUE(workbench_.WantsKeyboard()) << "the field still waits for keys";
}

// As soon as for a field of the workbench: the page asks while it handles the tap.
TEST_F(TouchKeyboardTest, ATapOnATextFieldOfTheStoryAsksForTheKeyboard) {
  AddNoteStory();
  workbench_.State().selected_story_id = "inputs-note--default";
  workbench_.State().compact_view = "canvas";
  workbench_.State().touch = true;
  input_.Frames(4);
  const ImGuiWindow* view = ImGui::FindWindowByName("##compact-canvas");
  const ImVec2 middle(view->Pos.x + (view->Size.x * 0.5F), view->Pos.y + (view->Size.y * 0.5F));
  Finger(Phase::kDown, middle);  // three frames: the story's field has the keys
  EXPECT_TRUE(workbench_.WantsKeyboard()) << "while the page handles the tap";
  Finger(Phase::kUp, middle);
  EXPECT_TRUE(workbench_.WantsKeyboard()) << "the field still waits for keys";
}

TEST_F(TouchKeyboardTest, AScrollThatStartsOnATextFieldDoesNot) {
  ImGui::GetIO().DisplaySize = ImVec2(static_cast<float>(kPhoneWidth), 420.0F);  // it scrolls
  ShowControls();
  const ImVec2 start = TextField();
  Finger(Phase::kDown, start);
  for (int step = 1; step <= 4; ++step) {
    Finger(Phase::kMove, ImVec2(start.x, start.y - (20.0F * static_cast<float>(step))));
  }
  EXPECT_FALSE(workbench_.WantsKeyboard());
  Finger(Phase::kUp, ImVec2(start.x, start.y - 80.0F));
}

TEST_F(TouchKeyboardTest, ATapElsewhereLetsTheKeyboardGo) {
  ShowControls();
  Finger(Phase::kDown, TextField());
  Finger(Phase::kUp, TextField());
  ASSERT_TRUE(workbench_.WantsKeyboard());
  const ImVec2 beside(30.0F, TextField().y);  // the control's label
  Finger(Phase::kDown, beside);
  Finger(Phase::kUp, beside);
  EXPECT_FALSE(workbench_.WantsKeyboard());
}

TEST_F(TouchKeyboardTest, ATabletKeepsItsLayoutWhileTheKeyboardTakesHeight) {
  ImGui::GetIO().DisplaySize = ImVec2(1280.0F, 800.0F);  // held sideways: docked panels
  workbench_.State().selected_story_id = "display-status-badge--warning";
  workbench_.State().touch = true;
  input_.Frames(4);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  const ImVec2 field = DockedTextField();
  Finger(Phase::kDown, field);
  Finger(Phase::kUp, field);
  ASSERT_TRUE(input_.IsEditingText());

  ImGui::GetIO().DisplaySize = ImVec2(1280.0F, 430.0F);  // the keyboard is up
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  EXPECT_TRUE(input_.IsEditingText()) << "the page would let the keyboard go";

  input_.Press(ImGuiKey_Enter);  // the field lets go: the layout fits the window again
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().layout, LayoutClass::kCompact);
}

}  // namespace
}  // namespace dsb::app_ui
