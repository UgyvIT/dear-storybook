// What the workbench shows, for automated checks of a page in a browser.

#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/mode_parser.h"

#include "workbench_ui.h"

namespace dsb::app_ui {

std::string WorkbenchUi::StateJson() const {
  Json state = Json::object();
  state["layout"] = LayoutClassName(state_.layout);
  state["activeView"] = state_.layout == LayoutClass::kCompact
                            ? std::string(compact_.Shown(state_.compact_view).Id())
                            : std::string();
  state["touch"] = state_.touch;
  state["story"] = state_.selected_story_id;
  state["mode"] = FormatMode(state_.mode, space_);
  state["storyRuns"] = story_.Session() != nullptr && !story_.Failure().has_value();
  state["uiScale"] = state_.ui_scale_percent;
  state["search"] = state_.search;
  state["canvas"] = {{"fit", state_.canvas.fit}, {"zoom", state_.canvas.zoom}};
  // A text field has the keyboard: a phone should show its on-screen keyboard.
  state["keyboard"] = ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantTextInput;
  // What a finger last scrolled, how far it is scrolled now, and whether it has come to rest
  // (no finger down, no fling, no input waiting).
  if (const ImGuiWindow* scrolled = touch_.Scrolled(ImGuiAxis_Y)) {
    state["scroll"] = {
        {"window", scrolled->Name}, {"y", scrolled->Scroll.y}, {"settled", !touch_.Busy()}};
  }
  return DumpJson(state);
}

}  // namespace dsb::app_ui
