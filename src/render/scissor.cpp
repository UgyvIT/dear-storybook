#include "scissor.h"

#include <algorithm>
#include <cmath>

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
  const float y1 = ClampCoordinate(max_y);
  const int height = static_cast<int>(y1 - ClampCoordinate(min_y));
  // glScissor counts rows from the bottom and truncates the framebuffer's height less max_y,
  // which for a whole height is that height less ceil(max_y): from the top, the first row is
  // ceil(max_y) less the height.
  const Rect scissor{static_cast<int>(x0), static_cast<int>(std::ceil(y1)) - height,
                     static_cast<int>(ClampCoordinate(max_x) - x0), height};
  return Intersect(scissor, target);
}

}  // namespace dsb::render
