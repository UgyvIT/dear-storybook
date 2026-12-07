#pragma once

#include <array>
#include <string>
#include <vector>

#include <imgui.h>

namespace dsb::harness {

/// One key going down or up. Modifiers are keys too (ImGuiMod_Ctrl, ImGuiMod_Shift, ...). The
/// key is named as ImGui reports it: with ImGui's Mac behaviour (io.ConfigMacOSXBehaviors),
/// which swaps Cmd and Ctrl, ImGuiMod_Ctrl is the key held as Cmd, and the story sees Ctrl.
struct KeyEvent {
  ImGuiKey key = ImGuiKey_None;
  bool down = false;

  bool operator==(const KeyEvent&) const = default;
};

/// The input a story receives during one frame, in canvas pixels. The default is no input:
/// the mouse is away from the canvas and nothing is pressed, which is what snapshots use.
struct FrameInput {
  bool mouse_inside = false;  ///< Whether mouse_x and mouse_y are meaningful.
  float mouse_x = 0.0F;
  float mouse_y = 0.0F;
  std::array<bool, 3> mouse_down{};  ///< Left, right, middle.
  float wheel_x = 0.0F;
  float wheel_y = 0.0F;
  std::vector<KeyEvent> keys{};  ///< In the order they happened.
  std::string text{};            ///< Characters typed, UTF-8.
  float delta_time = 1.0F / 60.0F;
  /// Image pixels per canvas pixel, in [1, kMaxPixelDensity], and lowered further for a canvas
  /// too wide or tall for an image (kMaxImageExtent) at that density. Above 1 the story keeps
  /// its layout, input coordinates and metrics, but its fonts are rasterised at that density
  /// and Capture() is that much larger, as on a HiDPI screen: a zoomed-in canvas stays sharp.
  /// Snapshots use 1.
  float pixel_density = 1.0F;
};

/// The densest a story is rendered: 4 x 4 image pixels per canvas pixel.
inline constexpr float kMaxPixelDensity = 4.0F;

}  // namespace dsb::harness
