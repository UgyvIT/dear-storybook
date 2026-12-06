#include "number_format.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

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
      if (field.meta.step) {
        return std::format("%.{}f", StepDecimals(*field.meta.step));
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

double SnapToStep(double value, const describe::FieldMeta& meta) noexcept {
  if (!meta.step || *meta.step <= 0.0) {
    return value;
  }
  const double step = *meta.step;
  const double base = meta.min.value_or(0.0);
  double steps = std::round((value - base) / step);
  if (meta.max && base + (steps * step) > *meta.max) {
    steps = std::floor((*meta.max - base) / step);  // the last step inside the range
  }
  if (meta.min && steps < 0.0) {
    steps = 0.0;  // the minimum is the first step
  }
  const double scale = std::pow(10.0, StepDecimals(step));
  return std::round((base + (steps * step)) * scale) / scale;  // 0.35, not 0.35000000000000003
}

}  // namespace dsb::controls
