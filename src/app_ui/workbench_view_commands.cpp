#include "workbench_view_commands.h"

#include <algorithm>
#include <span>
#include <string>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"

namespace dsb::app_ui {
namespace {

// "Show <title>" for each tab, with the tab's shortcut while there is one.
void AddTabCommands(CommandRegistry& registry, const std::vector<const Panel*>& tabs,
                    std::span<const ImGuiKeyChord> shortcuts) {
  for (std::size_t index = 0; index < tabs.size(); ++index) {
    const Panel* panel = tabs[index];
    registry.Add({.id = "view.show-" + std::string(panel->Id()),
                  .title = "Show " + std::string(panel->Title()),
                  .icon = panel->Icon(),
                  .shortcut = index < shortcuts.size() ? shortcuts[index] : ImGuiKey_None,
                  .run = [panel] { ShowPanel(*panel); }});
  }
}

}  // namespace

void ShowPanel(const Panel& panel) {
  // The focused window's tab is the one its dock node shows.
  ImGui::SetWindowFocus(WindowName(panel).c_str());
}

void RegisterViewCommands(CommandRegistry& registry, const ViewTargets& targets) {
  AddTabCommands(registry, targets.centre, shortcut::kCentreTabs);
  AddTabCommands(registry, targets.right, shortcut::kRightTabs);
  const StoryHost* story = targets.story;
  ActionsPanel* actions = targets.actions;
  registry.Add({.id = "actions.clear",
                .title = "Clear actions",
                .icon = icons::kEraser,
                .enabled = [story] { return story->Session() != nullptr; },
                .run = [story, actions] { actions->Clear(*story->Session()); }});
  LogsPanel* logs = targets.logs;
  registry.Add({.id = "logs.show-warnings",
                .title = "Show warnings",
                .icon = icons::kTriangleAlert,
                .run = [logs] {
                  logs->SetFilter(LogFilter::kWarnings);
                  ShowPanel(*logs);
                }});
}

}  // namespace dsb::app_ui
