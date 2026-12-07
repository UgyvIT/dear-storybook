#include "scissor.h"

#include <algorithm>

namespace dsb::render {
namespace {

// Far outside any image, and small enough that a difference of clamped values fits in an int,
// outside which converting it would be undefined. Such a difference is rounded once a value is
// clamped, but only for edges this far out, whose rows Intersect cuts away anyway.
constexpr float kLimit = 16777216.0F;  // 2^24

float ClampCoordinate(float value) {
  return std::clamp(value, -kLimit, kLimit);
}

}  // namespace

Rect ScissorRect(const ClipRect& clip, float display_x, float display_y, float scale_x,
                 float scale_y, const Rect& target) {
  const float min_x = (clip.x0 - display_x) * scale_x;
  const float min_y = (clip.y0 - display_y) * scale_y;
  const float max_x = (clip.x1 - display_x) * scale_x;
  const float max_y = (clip.y1 - display_y) * scale_y;
  if (!(max_x > min_x) || !(max_y > min_y)) {  // also rejects NaN
    return {};
  }
  const float x0 = ClampCoordinate(min_x);
  const float y1 = ClampCoordinate(max_y);
  const int height = static_cast<int>(y1 - ClampCoordinate(min_y));
  // glScissor counts rows from the bottom of the framebuffer, the target here, and its first one
  // is the framebuffer's height less max_y truncated towards zero, which rounds down above the
  // bottom and up past it. From the top, the box starts its height above that row.
  const int framebuffer_height = target.y + target.height;
  const int bottom = static_cast<int>(static_cast<float>(framebuffer_height) - y1);
  const Rect scissor{static_cast<int>(x0), framebuffer_height - bottom - height,
                     static_cast<int>(ClampCoordinate(max_x) - x0), height};
  return Intersect(scissor, target);
}

}  // namespace dsb::render
