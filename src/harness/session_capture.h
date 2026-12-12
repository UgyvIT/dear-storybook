#pragma once

// A session's picture of its current frame: the image, what it was rasterized from, and its
// version. A frame that would rasterize exactly as the captured one keeps the image.

#include <cstdint>

#include "dsb/image/image.h"
#include "dsb/render/software_renderer.h"

#include "capture_key.h"

struct ImDrawData;

namespace dsb::harness {

class SessionCapture {
 public:
  /// Makes the image show `view` (the captured part of a frame, its display rectangle and scale
  /// set) over `background`, unless it shows exactly that already. Transparent backgrounds come
  /// out unpremultiplied.
  void Update(render::SoftwareRenderer& renderer, const ImDrawData& view, Rgba8 background,
              bool transparent);
  /// Matches no frame: a new context has new textures.
  void Forget();

  [[nodiscard]] const Image& Picture() const noexcept { return image_; }
  [[nodiscard]] std::uint64_t Version() const noexcept { return version_; }
  [[nodiscard]] const render::RenderStats& Stats() const noexcept { return stats_; }

 private:
  Image image_;
  CaptureKey key_;       // what image_ was rasterized from
  CaptureKey next_key_;  // the current frame's, kept to reuse its memory
  std::uint64_t version_ = 0;
  render::RenderStats stats_;
};

}  // namespace dsb::harness
