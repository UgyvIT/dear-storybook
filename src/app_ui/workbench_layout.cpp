#include "workbench_layout.h"

#include <vector>

#include <imgui.h>
#include <imgui_internal.h>

namespace dsb::app_ui {
namespace {

void Dock(const Panel& panel, ImGuiID node) {
  ImGui::DockBuilderDockWindow(WindowName(panel).c_str(), node);
}

// Docks `group` as tabs of `node`, in order.
void DockGroup(const std::vector<const Panel*>& group, ImGuiID node) {
  for (const Panel* panel : group) {
    Dock(*panel, node);
  }
}

void BuildDefaultLayout(ImGuiID dock, ImVec2 size, const Tokens& tokens,
                        const DefaultLayout& layout) {
  ImGui::DockBuilderRemoveNode(dock);
  ImGui::DockBuilderAddNode(dock, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dock, size);
  ImGuiID centre = dock;
  float width = size.x;
  if (layout.left != nullptr) {
    const float left_width = tokens.Px(metrics::kSidebarWidth);
    Dock(*layout.left,
         ImGui::DockBuilderSplitNode(centre, ImGuiDir_Left, left_width / width, nullptr, &centre));
    width -= left_width;
  }
  if (!layout.right.empty()) {
    DockGroup(layout.right, ImGui::DockBuilderSplitNode(
                                centre, ImGuiDir_Right,
                                tokens.Px(metrics::kRightPanelWidth) / width, nullptr, &centre));
  }
  DockGroup(layout.centre, centre);
  ImGui::DockBuilderFinish(dock);
}

const ImGuiWindowSettings* SettingsOf(const Panel& panel) {
  return ImGui::FindWindowSettingsByID(ImHashStr(WindowName(panel).c_str()));
}

void DockNewcomers(const std::vector<const Panel*>& group) {
  ImGuiID home = 0;
  for (const Panel* panel : group) {
    const ImGuiWindowSettings* settings = SettingsOf(*panel);
    if (settings != nullptr && settings->DockId != 0) {
      home = settings->DockId;
      break;
    }
  }
  if (home == 0) {
    return;  // none of the group was docked: leave the layout as the user made it
  }
  for (const Panel* panel : group) {
    if (SettingsOf(*panel) == nullptr) {
      Dock(*panel, home);
    }
  }
}

}  // namespace

void DockNewPanels(const DefaultLayout& layout) {
  DockNewcomers(layout.right);
  DockNewcomers(layout.centre);
}

void DrawDockSpace(const Tokens& tokens, const DefaultLayout& layout) {
  const ImGuiID dock = ImGui::GetID("workbench");
  const ImVec2 size = ImGui::GetContentRegionAvail();
  if (ImGui::DockBuilderGetNode(dock) == nullptr) {
    BuildDefaultLayout(dock, size, tokens, layout);
  }
  ImGui::DockSpace(dock, size);
}

}  // namespace dsb::app_ui
