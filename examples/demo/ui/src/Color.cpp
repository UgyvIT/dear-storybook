#include "Color.h"

#include <algorithm>
#include <cmath>

namespace demo::ui::detail {

ImU32 Mix(ImU32 top, ImU32 bottom, float opacity) noexcept {
  const float alpha = std::clamp(opacity, 0.0F, 1.0F);
  const auto blend = [&](unsigned shift) -> ImU32 {
    const auto over = static_cast<float>((top >> shift) & 0xFFU);
    const auto under = static_cast<float>((bottom >> shift) & 0xFFU);
    return static_cast<ImU32>(std::lround((over * alpha) + (under * (1.0F - alpha)))) << shift;
  };
  return blend(IM_COL32_R_SHIFT) | blend(IM_COL32_G_SHIFT) | blend(IM_COL32_B_SHIFT)
         | (0xFFU << IM_COL32_A_SHIFT);
}

}  // namespace demo::ui::detail
