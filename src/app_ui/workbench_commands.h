#pragma once

#include "app_context.h"
#include "commands.h"
#include "overlays/command_palette.h"
#include "overlays/shortcut_overlay.h"
#include "panels/canvas_panel.h"
#include "panels/sidebar.h"

namespace dsb::app_ui {

/// What the workbench's commands act on. Every pointer is set and outlives the registry.
struct CommandTargets {
  const AppContext* app = nullptr;
  CanvasPanel* canvas = nullptr;
  SidebarPanel* sidebar = nullptr;
  CommandPalette* palette = nullptr;
  ShortcutOverlay* shortcuts = nullptr;
};

/// Adds the workbench's actions (zoom, fit, restart, reset the props, ...) to `registry`, so
/// the toolbar, the shortcuts and the command palette all run the same code.
void RegisterWorkbenchCommands(CommandRegistry& registry, const CommandTargets& targets);

}  // namespace dsb::app_ui
