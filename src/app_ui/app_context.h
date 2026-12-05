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
/// the same actions as the shortcuts and the command palette.
struct AppContext {
  AppState& state;
  const services::WorkbenchService& service;
  StoryHost& story;
  CommandRegistry& commands;
  const Tokens& tokens;
};

}  // namespace dsb::app_ui
