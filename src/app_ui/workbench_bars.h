#pragma once

// The fixed windows of the workbench: the toolbar on top, the status bar at the bottom, the
// dock host between them, and the panels' own windows docked in it.

#include "panel.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// Begins the toolbar strip across the top of the main viewport; always call EndToolbar.
[[nodiscard]] bool BeginToolbar(const Tokens& tokens);
void EndToolbar();
/// Begins the status bar strip across the bottom, in the caption font; always call
/// EndStatusBar.
[[nodiscard]] bool BeginStatusBar(const Tokens& tokens);
void EndStatusBar();

/// Begins the window that holds the dock space between the bars; always call EndDockHost.
[[nodiscard]] bool BeginDockHost(const Tokens& tokens);
void EndDockHost();

/// Begins `panel`'s window (edgeless panels without padding); always call ImGui::End.
[[nodiscard]] bool BeginPanel(const Panel& panel);

}  // namespace dsb::app_ui
