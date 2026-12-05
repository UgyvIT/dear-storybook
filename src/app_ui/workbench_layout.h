#pragma once

#include <vector>

#include "panel.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// Where the panels go when there is no saved layout: the sidebar on the left, the props and
/// logs on the right, the canvas and its neighbours in the middle, as tabs.
struct DefaultLayout {
  const Panel* left = nullptr;  ///< Null: no left column.
  std::vector<const Panel*> right{};
  std::vector<const Panel*> centre{};
};

/// The dock space, filling the current window. When it has no layout yet (first launch, or a
/// saved layout that was lost) the panels are docked as `layout` says.
void DrawDockSpace(const Tokens& tokens, const DefaultLayout& layout);

/// Docks the panels a just loaded layout does not know (added since it was saved) beside the
/// first panel of their group, `layout.right` or `layout.centre`, that it does know. Call after
/// ImGui::LoadIniSettingsFromMemory, before the first frame.
void DockNewPanels(const DefaultLayout& layout);

}  // namespace dsb::app_ui
