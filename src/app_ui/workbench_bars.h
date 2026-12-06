#pragma once

// The fixed windows of the workbench: the toolbar on top, the status bar at the bottom, the
// dock host between them, and the panels' own windows docked in it.

#include "imgui_flags.h"
#include "layout_class.h"
#include "panel.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The workbench's own windows, which sit where it puts them: the bars, the dock host, the
/// compact layout's view.
inline constexpr ImGuiWindowFlags kFixedWindowFlags =
    CombineFlags(ImGuiWindowFlags_NoDecoration, ImGuiWindowFlags_NoMove, ImGuiWindowFlags_NoDocking,
                 ImGuiWindowFlags_NoSavedSettings, ImGuiWindowFlags_NoBringToFrontOnFocus);

/// Begins the toolbar strip across the top of the main viewport, taller in the compact
/// `layout`; always call EndToolbar.
[[nodiscard]] bool BeginToolbar(const Tokens& tokens, LayoutClass layout = LayoutClass::kDesktop);
void EndToolbar();
/// Begins the status bar strip across the bottom, in the caption font; always call
/// EndStatusBar.
[[nodiscard]] bool BeginStatusBar(const Tokens& tokens);
void EndStatusBar();

/// The y coordinate right below the toolbar, where a banner goes.
[[nodiscard]] float BelowToolbar(const Tokens& tokens, LayoutClass layout = LayoutClass::kDesktop);

/// Begins the window that holds the dock space between the bars, `banner` pixels lower for a
/// banner under the toolbar; always call EndDockHost.
[[nodiscard]] bool BeginDockHost(const Tokens& tokens, float banner = 0.0F);
void EndDockHost();

/// Begins `panel`'s window (edgeless panels without padding); always call ImGui::End.
[[nodiscard]] bool BeginPanel(const Panel& panel);

}  // namespace dsb::app_ui
