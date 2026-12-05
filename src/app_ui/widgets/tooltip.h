#pragma once

#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Shows `text` in a tooltip once the last item has been hovered for ImGui's tooltip delay,
/// with `keys`, the item's shortcut, as a key hint after it. Returns whether it is shown.
bool ItemTooltip(const Tokens& tokens, std::string_view text, std::string_view keys = {});

/// The tooltip itself, shown now: for callers that decide when (or where, with
/// ImGui::SetNextWindowPos) it appears. Text wraps at 320 px.
void ShowTooltip(const Tokens& tokens, std::string_view text, std::string_view keys = {});

}  // namespace dsb::app_ui
