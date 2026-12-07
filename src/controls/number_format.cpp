#include "number_format.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <optional>
#include <string>

#include "dsb/describe/control_hint.h"

namespace dsb::controls {
namespace {

constexpr int kMaxDecimals = 6;
constexpr double kRangeDragFraction = 1.0 / 200.0;
constexpr float kIntegerDragSpeed = 1.0F;
constexpr float kFloatDragSpeed = 0.1F;

std::string EscapedUnit(const std::string& unit) {
  std::string escaped;
  for (const char c : unit) {
    escaped += c;
    if (c == '%') {
      escaped += '%';
    }
  }
  return escaped;
}

std::string ValueFormat(const describe::Field& field) {
  switch (field.kind) {
    case describe::FieldKind::kInt:
      return "%lld";
    case describe::FieldKind::kUInt:
      return "%llu";
    default:
      if (const std::optional<int> decimals = GridDecimals(field.meta)) {
        return std::format("%.{}f", *decimals);
      }
      return "%g";
  }
}

}  // namespace

int StepDecimals(double step) noexcept {
  double scaled = std::abs(step);
  for (int decimals = 0; decimals < kMaxDecimals; ++decimals) {
    if (std::abs(scaled - std::round(scaled)) < 1e-9 * std::max(1.0, scaled)) {
      return decimals;
    }
    scaled *= 10.0;
  }
  return kMaxDecimals;
}

std::optional<int> GridDecimals(const describe::FieldMeta& meta) {
  if (!meta.step) {
    return std::nullopt;
  }
  const int decimals = std::max(StepDecimals(*meta.step), meta.min ? StepDecimals(*meta.min) : 0);
  const double scale = std::pow(10.0, decimals);
  // A whole number of the last decimal: 1e-6 * 1e6 need not come to exactly 1. StepDecimals
  // counts no more than six, so 2.5e-6 and a minimum of 1e-7 are not.
  const auto whole = [scale](double value) {
    constexpr double kSlack = 1e-9;
    const double scaled = std::abs(value) * scale;
    return std::abs(scaled - std::round(scaled)) < kSlack * std::max(1.0, scaled);
  };
  if (*meta.step == 0.0 || !whole(*meta.step) || (meta.min && !whole(*meta.min))) {
    return std::nullopt;
  }
  return decimals;
}

std::string NumberFormat(const describe::Field& field) {
  std::string format = ValueFormat(field);
  if (!field.meta.unit.empty()) {
    format += ' ';
    format += EscapedUnit(field.meta.unit);
  }
  return format;
}

float DragSpeed(const describe::FieldMeta& meta, describe::FieldKind kind) noexcept {
  // ImGui multiplies the speed by the mouse's move: an infinite one would give NaN for no move.
  constexpr double kMaxSpeed = std::numeric_limits<float>::max();
  if (meta.step && *meta.step > 0.0 && *meta.step <= kMaxSpeed) {
    return static_cast<float>(*meta.step);
  }
  if (meta.min && meta.max && *meta.max > *meta.min
      && describe::SliderCanShow(kind, *meta.min, *meta.max)) {
    const double speed = (*meta.max - *meta.min) * kRangeDragFraction;
    if (speed <= kMaxSpeed) {
      return static_cast<float>(speed);
    }
  }
  const bool integer = kind == describe::FieldKind::kInt || kind == describe::FieldKind::kUInt;
  return integer ? kIntegerDragSpeed : kFloatDragSpeed;
}

double SnapToStep(double value, const describe::FieldMeta& meta, double lowest,
                  double highest) noexcept {
  if (!meta.step || *meta.step <= 0.0) {
    return value;
  }
  const double step = *meta.step;
  const double base = meta.min.value_or(0.0);
  const std::optional<int> decimals = GridDecimals(meta);
  const double scale = decimals ? std::pow(10.0, *decimals) : 1.0;
  // The value `steps` steps from the base, rounded: 0.35, not 0.35000000000000003.
  const auto at = [&](double steps) {
    const double exact = base + (steps * step);
    return decimals ? std::round(exact * scale) / scale : exact;
  };
  const double top = meta.max ? std::min(*meta.max, highest) : highest;
  const double bottom = meta.min ? std::max(*meta.min, lowest) : lowest;
  double steps = std::round((value - base) / step);
  // The last step inside the range, which a division can leave one short of: 0.3 / 0.1 is
  // 2.9999999999999996.
  if (at(steps) > top) {
    steps = std::floor((top - base) / step);
    if (at(steps + 1.0) <= top) {
      steps += 1.0;
    }
  } else if (at(steps) < bottom) {
    steps = std::ceil((bottom - base) / step);
    if (at(steps - 1.0) >= bottom) {
      steps -= 1.0;
    }
  }
  return at(steps);
}

}  // namespace dsb::controls
