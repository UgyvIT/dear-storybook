#include "SliderValue.h"

#include <cmath>
#include <format>

namespace demo::ui::detail {
namespace {

int DecimalsFor(const SliderProps& props) {
  if (props.step <= 0.0F) {
    return std::abs(props.max - props.min) > 10.0F ? 0 : 2;
  }
  constexpr int kMostDecimals = 3;
  float scaled = props.step;
  for (int decimals = 0; decimals < kMostDecimals; ++decimals) {
    if (std::abs(scaled - std::round(scaled)) < 1e-3F) {
      return decimals;
    }
    scaled *= 10.0F;
  }
  return kMostDecimals;
}

}  // namespace

std::string SliderValueText(float value, const SliderProps& props) {
  std::string text = std::format("{:.{}f}", value, DecimalsFor(props));
  if (!props.unit.empty()) {
    text.append(" ").append(props.unit);
  }
  return text;
}

}  // namespace demo::ui::detail
