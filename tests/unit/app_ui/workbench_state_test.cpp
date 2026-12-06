#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

Json StateOf(const WorkbenchUi& workbench) {
  Expected<Json> state = ParseJson(workbench.StateJson());
  EXPECT_TRUE(state.has_value());
  return state.value_or(Json::object());
}

TEST_F(WorkbenchUiTest, StateNamesTheLayoutStoryAndMode) {
  input_.Frames(3);
  const Json state = StateOf(workbench_);
  EXPECT_EQ(state.value("layout", ""), "desktop");
  EXPECT_EQ(state.value("story", ""), "display-status-badge--default");
  EXPECT_FALSE(state.value("mode", "").empty());
  EXPECT_TRUE(state.value("storyRuns", false));
  EXPECT_EQ(state.value("uiScale", 0), workbench_.State().ui_scale_percent);
}

TEST_F(WorkbenchUiTest, StateSaysWhenATextFieldWaitsForTyping) {
  input_.Frames(3);
  EXPECT_FALSE(StateOf(workbench_).value("keyboard", true));
  input_.Press(ImGuiKey_Slash);  // the story search takes the keyboard
  input_.Frames(2);
  EXPECT_TRUE(StateOf(workbench_).value("keyboard", false));
}

}  // namespace
}  // namespace dsb::app_ui
