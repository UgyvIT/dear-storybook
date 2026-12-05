#pragma once

#include <string_view>

#include "dsb/core/mode.h"

#include "app_context.h"

namespace dsb::app_ui {

/// The top bar's content: the storybook's name, a pill for every mode axis that offers a
/// choice, and the switch between the dark and light workbench at the right end.
void DrawWorkbenchToolbar(const AppContext& app, const ModeSpace& space, std::string_view program);

}  // namespace dsb::app_ui
