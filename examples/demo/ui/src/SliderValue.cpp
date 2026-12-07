#include "SliderValue.h"

#include <cmath>
#include <format>
#include <limits>
#include <string>

namespace demo::ui::detail {
namespace {

int DecimalsFor(const SliderProps& props) {
  if (props.step <= 0.0F) {
    return std::abs(props.max - props.min) > 10.0F ? 0 : 2;
  }
  // A float keeps about seven significant digits; six decimals are as many as a value below 10
  // still has.
  constexpr int kMostDecimals = 6;
  // How far from a whole number the rounding of a float leaves a step that is one: half a unit
  // in the last place for the step, and as much for each multiplication by ten, 3.5 in all. A
  // real fraction lies farther off, such as the 0.25 of 1000.25.
  constexpr float kRoundingError = 8.0F * std::numeric_limits<float>::epsilon();
  float scaled = props.step;
  for (int decimals = 0; decimals < kMostDecimals; ++decimals) {
    // A whole number of the last decimal: 0.1F * 10 is not exactly 1. A step below one of it,
    // such as 0.0005 at three decimals, is no whole number however close to 0 it comes.
    const float whole = std::round(scaled);
    if (whole >= 1.0F && std::abs(scaled - whole) <= kRoundingError * whole) {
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
