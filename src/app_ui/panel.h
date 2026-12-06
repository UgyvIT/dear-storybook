#pragma once

#include <string>
#include <string_view>

#include <imgui.h>

#include "app_context.h"

namespace dsb::app_ui {

/// One dockable panel of the workbench (Sidebar, Canvas, Controls, ...). The workbench owns
/// the window: it begins it with WindowName(), calls Draw for its body and ends it, so a panel
/// only draws content and the dock layout can refer to it by id.
class Panel {
 public:
  Panel() = default;
  Panel(const Panel&) = delete;
  Panel& operator=(const Panel&) = delete;
  Panel(Panel&&) = delete;
  Panel& operator=(Panel&&) = delete;
  virtual ~Panel() = default;

  /// Stable and unique: the ImGui window id and the key of the saved layout ("canvas").
  [[nodiscard]] virtual std::string_view Id() const = 0;
  /// The tab's text ("Canvas").
  [[nodiscard]] virtual std::string_view Title() const = 0;
  /// The tab's Lucide icon.
  [[nodiscard]] virtual char32_t Icon() const = 0;
  /// Extra flags for the panel's window, such as no scrolling for the canvas, which uses the
  /// wheel itself.
  [[nodiscard]] virtual ImGuiWindowFlags WindowFlags() const { return ImGuiWindowFlags_None; }
  /// Whether the panel draws to its window's edges, without the usual padding: the canvas
  /// paints its surround wall to wall.
  [[nodiscard]] virtual bool Edgeless() const { return false; }
  /// Draws the body; called between the window's Begin and End.
  virtual void Draw(AppContext& app) = 0;

  /// Draws the body as the workbench does, where the window is on screen (not a tab behind
  /// another, not collapsed), and notes it for Shown.
  void Show(AppContext& app) {
    shown_frame_ = ImGui::GetFrameCount();
    Draw(app);
  }
  /// Whether the frame being drawn, or between frames the one just drawn, showed the panel.
  [[nodiscard]] bool Shown() const { return shown_frame_ == ImGui::GetFrameCount(); }

 private:
  int shown_frame_ = -1;  ///< ImGui::GetFrameCount() when Show last drew the panel.
};

/// "<icon> Title###id": the tab shows the icon and title while ImGui identifies the window by
/// the id alone, so renaming a title never loses the saved layout.
[[nodiscard]] std::string WindowName(const Panel& panel);

}  // namespace dsb::app_ui
