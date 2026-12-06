#pragma once

#include <vector>

#include "app_state.h"
#include "commands.h"
#include "panel.h"
#include "panels/actions_panel.h"
#include "panels/logs_panel.h"
#include "story_host.h"

namespace dsb::app_ui {

/// What the view commands act on. Every pointer is set and outlives the registry.
struct ViewTargets {
  std::vector<const Panel*> centre{};  ///< The centre tabs, in order: 1, 2, 3.
  std::vector<const Panel*> right{};   ///< The right tabs, in order: Alt+1, Alt+2, Alt+3.
  ActionsPanel* actions = nullptr;
  LogsPanel* logs = nullptr;
  const StoryHost* story = nullptr;
  AppState* state = nullptr;
};

/// Adds the commands that bring panels forward ("Show Canvas", "Show Logs", ...) with the tab
/// shortcuts, "Clear actions" and "Show warnings", the status bar's way to the Logs panel.
void RegisterViewCommands(CommandRegistry& registry, const ViewTargets& targets);

/// Brings `panel`'s tab to the front of its dock node and gives it the keyboard, or in the
/// compact layout shows it.
void ShowPanel(const Panel& panel, AppState& state);

}  // namespace dsb::app_ui
