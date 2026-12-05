#pragma once

#include "dsb/services/workbench_service.h"

#include "app_state.h"
#include "commands.h"
#include "story_host.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// What a panel may touch while it draws. Panels change the AppState (select a story, toggle
/// the grid) and the workbench reacts after the frame's panels have drawn, so no panel needs
/// to know about another; the live story and the service are shared, and commands give panels
/// the same actions as the shortcuts and the command palette. Every pointer is set and outlives
/// the frame.
struct AppContext {
  AppState* state = nullptr;
  const services::WorkbenchService* service = nullptr;
  StoryHost* story = nullptr;
  CommandRegistry* commands = nullptr;
  const Tokens* tokens = nullptr;
};

}  // namespace dsb::app_ui
