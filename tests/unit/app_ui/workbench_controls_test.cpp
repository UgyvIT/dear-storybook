#include <string>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"

#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::WithAlt;
using dsb::testing::WithShift;

// The Controls panel's first field, the badge's text, in the 1280 x 800 default layout: past
// the end of the text, so a click puts the caret there.
constexpr ImVec2 kTextField(1200.0F, 92.0F);

class WorkbenchControlsTest : public WorkbenchUiTest {
 protected:
  [[nodiscard]] std::string Text() {
    return describe::ToJson(workbench_.Story().Session()->Args().Reflect()).at("text").dump();
  }
};

// Alt+Down opens the next story while the field still has the keyboard: neither what was typed
// nor what is typed next reaches that story.
TEST_F(WorkbenchControlsTest, AltDownWhileTypingLeavesTheNextStoryAsItWas) {
  workbench_.State().selected_story_id = "display-status-badge--default";
  input_.Frames(3);
  input_.Click(kTextField);
  input_.Type("ly");
  ASSERT_EQ(Text(), "\"Receivedly\"");
  input_.Press(WithAlt(ImGuiKey_DownArrow));
  input_.Frames(2);
  ASSERT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
  input_.Type("!");
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(Text(), "\"Waiting for truck\"");
}

// Save as story is a dialog about the story it was opened for: Alt+Down waits until it closes.
TEST_F(WorkbenchControlsTest, KeepsTheStoryWhileTheSaveDialogIsOpen) {
  workbench_.State().selected_story_id = "display-status-badge--default";
  input_.Frames(3);
  input_.Click(kTextField);
  input_.Press(ImGuiKey_Escape);          // keeps the keyboard focus on the field
  input_.Press(WithShift(ImGuiKey_Tab));  // wraps to Save as story
  input_.Press(ImGuiKey_Space);
  input_.Frames(2);
  ASSERT_TRUE(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId));
  input_.Press(WithAlt(ImGuiKey_DownArrow));
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--default");
  input_.Press(ImGuiKey_Escape);  // leaves the name field...
  input_.Press(ImGuiKey_Escape);  // ...and closes the dialog
  input_.Frames(2);
  ASSERT_FALSE(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId));
  input_.Press(WithAlt(ImGuiKey_DownArrow));
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
}

// A window narrowed to the compact layout shows the canvas alone, not the Controls panel that
// opened the dialog: the dialog stays, with what was typed into it.
TEST_F(WorkbenchControlsTest, KeepsTheSaveDialogAcrossALayoutChange) {
  workbench_.State().selected_story_id = "display-status-badge--default";
  input_.Frames(3);
  input_.Click(kTextField);
  input_.Press(ImGuiKey_Escape);          // keeps the keyboard focus on the field
  input_.Press(WithShift(ImGuiKey_Tab));  // wraps to Save as story
  input_.Press(ImGuiKey_Space);
  input_.Type("Again");
  ImGui::GetIO().DisplaySize = ImVec2(900.0F, 800.0F);
  input_.Frames(3);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kCompact);
  EXPECT_TRUE(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId));
  ImGui::GetIO().DisplaySize = ImVec2(1280.0F, 800.0F);
  input_.Frames(3);
  EXPECT_TRUE(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId));
  const ImGuiWindow* dialog = ImGui::FindWindowByName("Save as story");
  ASSERT_NE(dialog, nullptr);
  EXPECT_TRUE(dialog->Active);
}

}  // namespace
}  // namespace dsb::app_ui
