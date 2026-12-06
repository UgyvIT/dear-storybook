#pragma once

#include <string_view>

#include "app_context.h"

namespace dsb::app_ui {

/// What a panel that needs a running story shows without one: that the selected story did not
/// open, as the canvas explains, or that no story is selected. `purpose` ends "Pick a story in
/// the sidebar to ...", such as "edit its props".
void DrawNoSession(const AppContext& app, char32_t icon, std::string_view purpose);

}  // namespace dsb::app_ui
