#include "primitive_log.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <span>

namespace dsb::harness {
namespace {

// Far outside any image, so that converting to int is defined (the scissor uses the same).
constexpr float kLimit = 16777216.0F;  // 2^24

// One pixel more on every side than the coordinates reach: the rasterizer samples pixel
// centres inside the triangle's hull, and this leaves room for every rounding on the way.
constexpr int kMargin = 1;

int Down(float value) {
  return static_cast<int>(std::floor(std::clamp(value, -kLimit, kLimit))) - kMargin;
}
int Up(float value) {
  return static_cast<int>(std::ceil(std::clamp(value, -kLimit, kLimit))) + kMargin;
}

Rect Box(float min_x, float min_y, float max_x, float max_y) {
  const int x0 = Down(min_x);
  const int y0 = Down(min_y);
  return {.x = x0, .y = y0, .width = Up(max_x) - x0, .height = Up(max_y) - y0};
}

}  // namespace

// Bytes, not values, as CaptureKey compares: equal bytes rasterize to equal pixels. Values that
// are equal in other bytes (0.0 and -0.0) only count as damage they are not, which costs a redraw
// of their box; ImDrawVert and ImVec4 are floats and a colour, without padding.
bool PrimitiveLog::Primitive::SameAs(const Primitive& other) const noexcept {
  // NOLINTNEXTLINE(bugprone-suspicious-memory-comparison): bytes on purpose, see above
  return std::memcmp(vertices.data(), other.vertices.data(), sizeof(vertices)) == 0
         // NOLINTNEXTLINE(bugprone-suspicious-memory-comparison): bytes on purpose, see above
         && std::memcmp(&clip, &other.clip, sizeof(clip)) == 0 && texture == other.texture;
}

void PrimitiveLog::Assign(const ImDrawData& view, const Rect& bounds) {
  primitives_.clear();
  bounds_ = bounds;
  assigned_ = true;
  for (const ImDrawList* list : view.CmdLists) {
    for (const ImDrawCmd& command : list->CmdBuffer) {
      AddCommand(view, *list, command);
    }
  }
}

void PrimitiveLog::Clear() noexcept {
  primitives_.clear();
  assigned_ = false;
}

void PrimitiveLog::AddCommand(const ImDrawData& view, const ImDrawList& list,
                              const ImDrawCmd& command) {
  const auto vertex_count = static_cast<std::size_t>(list.VtxBuffer.Size);
  const auto index_count = static_cast<std::size_t>(list.IdxBuffer.Size);
  if (command.UserCallback != nullptr || command.VtxOffset > vertex_count
      || command.IdxOffset > index_count || command.ElemCount > index_count - command.IdxOffset) {
    return;  // the renderer draws nothing for it
  }
  const std::span<const ImDrawVert> vertices =
      std::span<const ImDrawVert>(list.VtxBuffer.Data, vertex_count).subspan(command.VtxOffset);
  const std::span<const ImDrawIdx> indices =
      std::span<const ImDrawIdx>(list.IdxBuffer.Data, index_count)
          .subspan(command.IdxOffset, command.ElemCount);
  if (!std::ranges::all_of(indices, [&](ImDrawIdx index) { return index < vertices.size(); })) {
    return;  // the renderer skips the whole command
  }
  const ImVec2 origin = view.DisplayPos;
  const ImVec2 scale = view.FramebufferScale;
  const auto px = [&](float x) { return (x - origin.x) * scale.x; };
  const auto py = [&](float y) { return (y - origin.y) * scale.y; };
  const ImVec4& clip_rect = command.ClipRect;
  const float clip_x0 = px(clip_rect.x);
  const float clip_y0 = py(clip_rect.y);
  const float clip_x1 = px(clip_rect.z);
  const float clip_y1 = py(clip_rect.w);
  if (std::isnan(clip_x0) || std::isnan(clip_y0) || std::isnan(clip_x1) || std::isnan(clip_y1)) {
    return;  // the scissor of a clip that is not a number is empty: the renderer draws nothing
  }
  const Rect clip = Intersect(Box(clip_x0, clip_y0, clip_x1, clip_y1), bounds_);
  for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
    Primitive primitive{
        .vertices = {vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]]},
        .clip = clip_rect,
        .texture = command.GetTexID(),
        .box = {}};
    float min_x = kLimit;
    float min_y = kLimit;
    float max_x = -kLimit;
    float max_y = -kLimit;
    bool finite = true;
    for (const ImDrawVert& corner : primitive.vertices) {
      const float x = px(corner.pos.x);
      const float y = py(corner.pos.y);
      finite = finite && std::isfinite(x) && std::isfinite(y);
      min_x = std::min(min_x, x);
      min_y = std::min(min_y, y);
      max_x = std::max(max_x, x);
      max_y = std::max(max_y, y);
    }
    // A position that is not a finite number: the triangle may reach anywhere in its clip.
    primitive.box = finite ? Intersect(Box(min_x, min_y, max_x, max_y), clip) : clip;
    primitives_.push_back(primitive);
  }
}

Rect PrimitiveLog::DamageTo(const PrimitiveLog& next) const {
  if (!assigned_ || !next.assigned_ || bounds_ != next.bounds_) {
    return next.assigned_ ? next.bounds_ : bounds_;
  }
  Rect damage{};
  const std::size_t shared = std::min(primitives_.size(), next.primitives_.size());
  for (std::size_t i = 0; i < shared; ++i) {
    if (!primitives_[i].SameAs(next.primitives_[i])) {
      damage = Union(Union(damage, primitives_[i].box), next.primitives_[i].box);
    }
  }
  for (std::size_t i = shared; i < primitives_.size(); ++i) {
    damage = Union(damage, primitives_[i].box);
  }
  for (std::size_t i = shared; i < next.primitives_.size(); ++i) {
    damage = Union(damage, next.primitives_[i].box);
  }
  return damage;
}

}  // namespace dsb::harness
