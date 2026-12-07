#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/assets/icons_lucide.h"
#include "dsb/harness/frame_input.h"

#include "canvas_input.h"
#include "canvas_layout.h"
#include "panel.h"

namespace dsb::app_ui {

/// The Canvas panel: the live story on its surround, with a zoom toolbar. A click on the story
/// gives it the keyboard and mouse (Esc or a click beside it takes them back), the middle
/// button pans, Ctrl+wheel zooms at the cursor. A story that fails shows an error card with
/// "Restart story" over its last good picture.
///
/// The panel only collects the story's input while it draws; the workbench steps the story
/// with TakeInput() after all panels have drawn, so a hidden canvas tab still runs the story.
class CanvasPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "canvas"; }
  [[nodiscard]] std::string_view Title() const override { return "Canvas"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kFrame; }
  [[nodiscard]] ImGuiWindowFlags WindowFlags() const override {
    return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
  }
  [[nodiscard]] bool Edgeless() const override { return true; }
  void Draw(AppContext& app) override;

  /// The story's input for this frame (none when the canvas was not drawn), then forgets it.
  [[nodiscard]] harness::FrameInput TakeInput();
  /// After the story's frame, before the workbench's ends: while the story has the keys and a
  /// text field of it wants typing, asks the platform for typing as a field of the workbench
  /// does, in the same frame. SDL sends no typed text otherwise, and a phone opens its keyboard
  /// only for a tap that leaves a field waiting.
  static void AskForTyping(const AppContext& app);

  /// The zoom actions of the toolbar, the shortcuts and the palette. They start from the zoom
  /// last shown, so zooming in from "fit" continues from what the user sees.
  void ZoomIn(AppState& state) const;
  void ZoomOut(AppState& state) const;
  static void ActualSize(AppState& state);
  static void Fit(AppState& state);

 private:
  /// The toolbar's buttons that a narrow toolbar leaves out, as it has room for them.
  struct ToolbarRoom {
    bool zoom_buttons = true;  ///< Zoom in and out; the keys, the palette and pinching still zoom.
    bool actual_size = true;
  };

  void DrawToolbar(const AppContext& app);
  // Moves the story `by` screen pixels; a fitted one first keeps the zoom the fit gave it.
  void Pan(CanvasOptions& options, ImVec2 by) const;
  [[nodiscard]] static ToolbarRoom RoomFor(const Tokens& tokens, float width);
  void DrawZoomControls(const AppContext& app, ToolbarRoom room) const;
  static void DrawViewToggles(const AppContext& app);
  /// The background and forced-state pills, when they fit before the screen x `right`.
  void DrawStoryControls(const AppContext& app, float right);
  void DrawStory(AppContext& app, const CanvasArea& area);
  // Where the options put the story. While the story has the keys, it is laid out at the size
  // its picture had when it took them: a popup it opens grows the picture, and the story must
  // not move or zoom from under the pointer to make room. Released, it is laid out whole again.
  [[nodiscard]] CanvasLayout LayOut(const AppContext& app, const CanvasArea& area,
                                    ImVec2 picture) const;
  void Interact(AppContext& app, const CanvasArea& area, const CanvasLayout& layout);
  // Pans, zooms and fits the view as the mouse, the wheel and two fingers ask; a pinch takes the
  // keys back from the story.
  void Navigate(AppState& state, const CanvasArea& area, const CanvasLayout& layout,
                bool hovered) const;

  CanvasInput input_;
  harness::FrameInput pending_{};
  float shown_zoom_ = 1.0F;
  std::optional<ImVec2> held_picture_{};    ///< See LayOut.
  std::vector<std::string> backgrounds_{};  ///< The mode space's, read once.
};

/// The caption above the story: "390 x 844 · Phone", "800 x 600" or "auto · 212 x 48".
[[nodiscard]] std::string CanvasCaption(const Viewport& viewport, ImVec2 image);

/// The toolbar's zoom text: "Fit · 50%" while fitting, "125%" otherwise.
[[nodiscard]] std::string ZoomLabel(bool fit, float zoom);

}  // namespace dsb::app_ui
