#include "scissor.h"

#include <algorithm>

namespace dsb::render {
namespace {

// Far outside any image, and small enough that differences of clamped values stay exact.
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
  const float y0 = ClampCoordinate(min_y);
  const Rect scissor{static_cast<int>(x0), static_cast<int>(y0),
                     static_cast<int>(ClampCoordinate(max_x) - x0),
                     static_cast<int>(ClampCoordinate(max_y) - y0)};
  return Intersect(scissor, target);
}

}  // namespace dsb::render
