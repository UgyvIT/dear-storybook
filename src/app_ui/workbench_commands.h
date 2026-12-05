#pragma once

#include "app_state.h"
#include "commands.h"
#include "panels/canvas_panel.h"
#include "story_host.h"

namespace dsb::app_ui {

/// What the workbench's commands act on. Every pointer is set and outlives the registry.
struct CommandTargets {
  AppState* state = nullptr;
  StoryHost* story = nullptr;
  CanvasPanel* canvas = nullptr;
};

/// Adds the workbench's actions (zoom, fit, restart, reset the props, ...) to `registry`, so
/// the toolbar, the shortcuts and the command palette all run the same code.
void RegisterWorkbenchCommands(CommandRegistry& registry, const CommandTargets& targets);

}  // namespace dsb::app_ui
