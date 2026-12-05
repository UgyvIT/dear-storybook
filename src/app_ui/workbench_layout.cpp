#include "workbench_layout.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace dsb::app_ui {
namespace {

void Dock(const Panel& panel, ImGuiID node) {
  ImGui::DockBuilderDockWindow(WindowName(panel).c_str(), node);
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
    const ImGuiID right = ImGui::DockBuilderSplitNode(
        centre, ImGuiDir_Right, tokens.Px(metrics::kRightPanelWidth) / width, nullptr, &centre);
    for (const Panel* panel : layout.right) {
      Dock(*panel, right);
    }
  }
  for (const Panel* panel : layout.centre) {
    Dock(*panel, centre);
  }
  ImGui::DockBuilderFinish(dock);
}

}  // namespace

void DrawDockSpace(const Tokens& tokens, const DefaultLayout& layout) {
  const ImGuiID dock = ImGui::GetID("workbench");
  const ImVec2 size = ImGui::GetContentRegionAvail();
  if (ImGui::DockBuilderGetNode(dock) == nullptr) {
    BuildDefaultLayout(dock, size, tokens, layout);
  }
  ImGui::DockSpace(dock, size);
}

}  // namespace dsb::app_ui
