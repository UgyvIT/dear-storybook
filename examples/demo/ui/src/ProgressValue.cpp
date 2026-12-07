#include "ProgressValue.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace demo::ui::detail {

std::string ProgressPercentText(float value) {
  // A float a hair short of a whole percent still makes it: 0.29F * 100 is 28.999998.
  constexpr float kRoundingError = 1e-4F;
  const float percent = std::clamp(value, 0.0F, 1.0F) * 100.0F;
  return std::format("{:.0f} %", std::floor(percent + kRoundingError));
}

}  // namespace demo::ui::detail
