// What the workbench shows, for automated checks of a page in a browser.

#include <string>

#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/mode_parser.h"

#include "workbench_ui.h"

namespace dsb::app_ui {

std::string WorkbenchUi::StateJson() const {
  Json state = Json::object();
  state["layout"] = "desktop";
  state["story"] = state_.selected_story_id;
  state["mode"] = FormatMode(state_.mode, space_);
  state["storyRuns"] = story_.Session() != nullptr && !story_.Failure().has_value();
  state["uiScale"] = state_.ui_scale_percent;
  state["search"] = state_.search;
  // A text field has the keyboard: a phone should show its on-screen keyboard.
  state["keyboard"] = ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantTextInput;
  return DumpJson(state);
}

}  // namespace dsb::app_ui
