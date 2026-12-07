#include "canvas_rulers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace dsb::app_ui {
namespace {

// Beyond this many ticks the ruler would be a solid band; a guard against absurd input.
constexpr int kMaxTicks = 4096;

}  // namespace

RulerScale ChooseRulerScale(float zoom, float min_label_gap, float min_tick_gap) {
  constexpr std::array<int, 10> kMajors{10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000};
  int major = kMajors.back();
  for (const int candidate : kMajors) {
    if (static_cast<float>(candidate) * zoom >= min_label_gap) {
      major = candidate;
      break;
    }
  }
  // As many short ticks per label as fit: tenths, fifths or halves.
  for (const int parts : {10, 5, 2}) {
    const int minor = major / parts;  // exact: checked divisible first
    if (major % parts == 0 && static_cast<float>(minor) * zoom >= min_tick_gap) {
      return {.minor = minor, .major = major};
    }
  }
  return {.minor = major, .major = major};
}

std::vector<RulerTick> RulerTicks(float origin, float zoom, float from, float to,
                                  const RulerScale& scale) {
  std::vector<RulerTick> ticks;
  if (zoom <= 0.0F || scale.minor <= 0 || scale.major <= 0 || to <= from) {
    return ticks;
  }
  // Only ticks whose story pixel an int holds: a story panned beyond them leaves no ticks, and
  // neither the indices nor their values overflow.
  const double step = scale.minor;
  const double limit = std::floor(std::numeric_limits<int>::max() / step);
  const double low = std::max(std::ceil((double{from} - origin) / zoom / step), -limit);
  const double high = std::min(std::floor((double{to} - origin) / zoom / step), limit);
  if (!(low <= high)) {  // also NaN
    return ticks;
  }
  const auto first = static_cast<int>(low);
  const auto last = static_cast<int>(high);
  for (int index = first; index <= last && static_cast<int>(ticks.size()) < kMaxTicks; ++index) {
    const int value = index * scale.minor;
    ticks.push_back({.screen = origin + (static_cast<float>(value) * zoom),
                     .value = value,
                     .major = value % scale.major == 0});
  }
  return ticks;
}

}  // namespace dsb::app_ui
