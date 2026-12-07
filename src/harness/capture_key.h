#pragma once

// What a capture is rasterized from, kept byte for byte so that a session can tell when the
// next frame would rasterize to the same picture and keep the one it has. The workbench draws a
// story at the display's rate, and most of those frames change nothing.

#include <cstddef>
#include <cstdint>
#include <vector>

#include "dsb/image/image.h"

struct ImDrawData;

namespace dsb::harness {

class CaptureKey {
 public:
  /// Everything the software renderer reads to rasterize `view` over `background`: the display
  /// rectangle and scale, every vertex, index and command (clip rectangle, texture id, offsets,
  /// count, callback), the background and whether it is transparent, and the renderer's
  /// texture generation, which stands for the pixels of its textures. The texture requests of
  /// the frame must have been acknowledged already, so that every command has its texture id.
  void Assign(const ImDrawData& view, Rgba8 background, bool transparent,
              std::uint64_t texture_generation);
  /// Matches no assigned key, as before the first capture.
  void Clear() noexcept { bytes_.clear(); }

  /// Equal keys rasterize to the same image. Exact: the bytes are compared, not a hash.
  bool operator==(const CaptureKey&) const = default;

 private:
  std::vector<std::byte> bytes_;  // reused from frame to frame
};

/// Asks every draw command of `draw_data` for its texture id, as a capture does. ImGui fails an
/// IM_ASSERT for a texture it never gave one (an ImTextureData the story did not register): a
/// frame calls this inside its assertion trap, after the renderer acknowledged the frame's
/// texture requests, so that it fails there instead of the capture aborting after it.
void CheckTextureIds(const ImDrawData& draw_data);

/// A capture version no session in the process has used (StorySession::CaptureVersion).
/// Thread-safe.
[[nodiscard]] std::uint64_t NextCaptureVersion();

}  // namespace dsb::harness
