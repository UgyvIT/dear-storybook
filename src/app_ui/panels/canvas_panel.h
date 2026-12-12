#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "dsb/assets/icons_lucide.h"
#include "dsb/harness/frame_input.h"

#include "canvas_input.h"
#include "canvas_layout.h"
#include "imgui_flags.h"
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
  /// No scrolling: the canvas uses the wheel itself. While the story has the keys, no keyboard
  /// navigation either: Tab would walk the toolbar too, and Space press its buttons, as the
  /// story moves its own focus and presses its own.
  [[nodiscard]] ImGuiWindowFlags WindowFlags() const override {
    return CombineFlags(ImGuiWindowFlags_NoScrollbar, ImGuiWindowFlags_NoScrollWithMouse,
                        story_has_keys_ ? ImGuiWindowFlags_NoNavInputs : ImGuiWindowFlags_None);
  }
  [[nodiscard]] bool Edgeless() const override { return true; }
  void Draw(AppContext& app) override;

  /// The story's input for this frame, then forgets it. When the canvas took no input (it was
  /// not drawn, or had no picture), only the releases of the keys the story still holds.
  [[nodiscard]] harness::FrameInput TakeInput();
  /// After the story's frame, before the workbench's ends, passes on what a story that did not
  /// fail asked of the platform in it:
  /// - over its picture, the mouse cursor it set (a value out of range shows Arrow), before
  ///   the first click too;
  /// - while it has the keys, the text it copied or cut, in a frame with a user activation (a
  ///   click, Enter, Space, or a copy or cut chord): a story never writes the clipboard by itself;
  /// - while it has the keys and a text field of it wants typing, typing, as a field of the
  ///   workbench asks for it, in the same frame. SDL sends no typed text otherwise, and a phone
  ///   opens its keyboard only for a tap that leaves a field waiting.
  static void ApplyStoryRequests(const AppContext& app);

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
    bool zoom_label = true;  ///< "Fit · 100%".
    int toggles = 3;         ///< How many of rulers, grid and frame, from the left.
  };

  void DrawToolbar(const AppContext& app);
  // Moves the story `by` screen pixels; a fitted one first keeps the zoom the fit gave it.
  void Pan(CanvasOptions& options, ImVec2 by) const;
  [[nodiscard]] static ToolbarRoom RoomFor(const Tokens& tokens, float width);
  void DrawZoomControls(const AppContext& app, ToolbarRoom room) const;
  static void DrawViewToggles(const AppContext& app, int count);
  /// The background and forced-state pills, when they fit before the screen x `right`.
  static void DrawStoryControls(const AppContext& app, float right);
  void DrawBody(AppContext& app);
  void DrawStory(AppContext& app, const CanvasArea& area);
  // Where the options put the story. While the story is in use (the pointer is on it, or it has
  // the keys), it is placed at the size its picture had when that began: a popup or tooltip it
  // opens grows the picture, and the story must not move or zoom from under the pointer to make
  // room (a tooltip would close, and open again, for ever). Out of use, or changed by the
  // workbench (StoryHost::Generation), the picture is placed whole again.
  [[nodiscard]] CanvasLayout LayOut(const AppContext& app, const CanvasArea& area,
                                    ImVec2 picture) const;
  // Starts, keeps or ends holding the picture for LayOut, after the frame's input.
  void HoldPicture(const AppContext& app, ImVec2 picture);
  void Interact(AppContext& app, const CanvasArea& area, const CanvasLayout& layout);
  // Pans, zooms and fits the view as the mouse, the wheel and two fingers ask; a pinch takes the
  // keys back from the story.
  void Navigate(AppState& state, const CanvasArea& area, const CanvasLayout& layout,
                bool hovered) const;

  CanvasInput input_;
  harness::FrameInput pending_{};
  bool collected_ = false;  ///< Interact gathered pending_ this frame.
  float shown_zoom_ = 1.0F;
  bool story_has_keys_ = false;  ///< As the panel last drew; see WindowFlags.
  /// The picture size LayOut places while the story is in use, and the StoryHost generation
  /// it was taken in.
  struct HeldPicture {
    ImVec2 size{};
    std::uint64_t generation = 0;
  };
  std::optional<HeldPicture> held_{};
};

/// The caption above the story: "390 x 844 · Phone", "800 x 600" or "auto · 212 x 48".
[[nodiscard]] std::string CanvasCaption(const Viewport& viewport, ImVec2 image);

/// The toolbar's zoom text: "Fit · 50%" while fitting, "125%" otherwise.
[[nodiscard]] std::string ZoomLabel(bool fit, float zoom);

/// A story's cursor as the platform backend can show it: the SDL backend indexes its cursors by
/// the value, so one out of range becomes Arrow.
[[nodiscard]] ImGuiMouseCursor ShowableCursor(ImGuiMouseCursor cursor) noexcept;

}  // namespace dsb::app_ui
