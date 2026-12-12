#pragma once

// The triangles a capture is rasterized from, in drawing order, to find where two frames can
// differ (ADR 0005). A pixel is the blend of the primitives that cover it, in order; where two
// frames agree primitive by primitive, a pixel covered only by agreeing ones comes out the same.
// So two frames differ at most inside the boxes of the primitives that differ, taken in both.

#include <array>
#include <vector>

#include <imgui.h>

#include "dsb/image/image.h"

namespace dsb::harness {

class PrimitiveLog {
 public:
  /// Records every triangle the software renderer would draw for `view` into a target of
  /// `bounds`, with the box of target pixels it can touch (cut to its clip rectangle). Skips
  /// what the renderer skips: callbacks and commands outside their buffers.
  void Assign(const ImDrawData& view, const Rect& bounds);
  /// Matches nothing: DamageTo from or to it is the whole target.
  void Clear() noexcept;

  /// Where `next` can draw other pixels than this log over the same target: the union of the
  /// boxes of the primitives that differ, position by position, in both logs, and of every
  /// primitive one log has beyond the other's length. Empty when both draw the same; the whole
  /// target when the two were recorded for different targets or one is cleared.
  [[nodiscard]] Rect DamageTo(const PrimitiveLog& next) const;

 private:
  struct Primitive {
    std::array<ImDrawVert, 3> vertices{};
    ImVec4 clip{};
    ImTextureID texture{};
    Rect box{};  // derived from the above: not compared

    [[nodiscard]] bool SameAs(const Primitive& other) const noexcept;
  };

  void AddCommand(const ImDrawData& view, const ImDrawList& list, const ImDrawCmd& command);

  std::vector<Primitive> primitives_;
  Rect bounds_{};
  bool assigned_ = false;
};

}  // namespace dsb::harness
