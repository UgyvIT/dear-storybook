#pragma once

// A session's picture of its current frame: the image, what it was rasterized from, and its
// version. A frame that would rasterize exactly as the captured one keeps the image; one that
// differs only in part is redrawn only there (ADR 0005).

#include <cstdint>

#include "dsb/harness/story_session.h"
#include "dsb/image/image.h"
#include "dsb/render/software_renderer.h"

#include "capture_key.h"
#include "primitive_log.h"

struct ImDrawData;

namespace dsb::harness {

class SessionCapture {
 public:
  /// Rasterizes every changed frame whole when false, as the tests that check the incremental
  /// one compare against (SessionConfig::incremental_capture).
  explicit SessionCapture(bool incremental) : incremental_(incremental) {}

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
  [[nodiscard]] const CaptureChange& Change() const noexcept { return change_; }

 private:
  // Everything besides the primitives that a picture is drawn from: when it changes, the next
  // picture is drawn whole.
  struct Frame {
    Rect bounds{};
    Rgba8 background{};
    bool transparent = false;
    std::uint64_t texture_generation = 0;
    float display_x = 0.0F;
    float display_y = 0.0F;
    float scale_x = 0.0F;
    float scale_y = 0.0F;
    bool operator==(const Frame&) const = default;
  };

  void Redraw(render::SoftwareRenderer& renderer, const ImDrawData& view, const Frame& frame);

  bool incremental_;
  Image image_;
  CaptureKey key_;       // what image_ was rasterized from
  CaptureKey next_key_;  // the current frame's, kept to reuse its memory
  PrimitiveLog log_;     // the same as primitives, to find where the next frame differs
  PrimitiveLog next_log_;
  Frame frame_{};
  std::uint64_t version_ = 0;
  render::RenderStats stats_;
  CaptureChange change_{};
};

}  // namespace dsb::harness
