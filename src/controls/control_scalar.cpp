#include "control_scalar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <variant>

#include <imgui.h>

#include "dsb/controls/touch_claim.h"
#include "dsb/describe/control_hint.h"

#include "control_row.h"
#include "number_format.h"

namespace dsb::controls {
namespace {

using describe::Field;
using describe::FieldValue;

constexpr double kFloatMax = std::numeric_limits<float>::max();

// A bound as a float: one past what a float holds is its limit, as converting it is undefined.
float FloatBound(double bound) {
  return static_cast<float>(std::clamp(bound, -kFloatMax, kFloatMax));
}

template <class T>
struct NumberTraits;

template <>
struct NumberTraits<ImS64> {
  static constexpr ImGuiDataType kType = ImGuiDataType_S64;
  static ImS64 From(const FieldValue& value) {
    const auto* held = std::get_if<std::int64_t>(&value);
    return held != nullptr ? *held : 0;
  }
  static FieldValue To(ImS64 value) {
    return FieldValue(std::in_place_type<std::int64_t>, static_cast<std::int64_t>(value));
  }
  static ImS64 FromDouble(double value) { return RoundToInteger<ImS64>(value); }
};

template <>
struct NumberTraits<ImU64> {
  static constexpr ImGuiDataType kType = ImGuiDataType_U64;
  static ImU64 From(const FieldValue& value) {
    const auto* held = std::get_if<std::uint64_t>(&value);
    return held != nullptr ? *held : 0;
  }
  static FieldValue To(ImU64 value) {
    return FieldValue(std::in_place_type<std::uint64_t>, static_cast<std::uint64_t>(value));
  }
  static ImU64 FromDouble(double value) { return RoundToInteger<ImU64>(value); }
};

template <>
struct NumberTraits<double> {
  static constexpr ImGuiDataType kType = ImGuiDataType_Double;
  static double From(const FieldValue& value) {
    const auto* held = std::get_if<double>(&value);
    return held != nullptr ? *held : 0.0;
  }
  static FieldValue To(double value) { return FieldValue(std::in_place_type<double>, value); }
  static double FromDouble(double value) { return value; }
};

// The range a control enforces: the field's bounds within what its C++ type holds, which Set
// refuses anything past (an int8_t has no room for 200), and the edited type's limits for the
// rest.
template <class T>
struct Bounds {
  T min = std::numeric_limits<T>::lowest();
  T max = std::numeric_limits<T>::max();
  bool clamped = false;  // narrower than the edited type
};

// A bound of the field as the edited type holds it: an integer one rounds inwards, as an int
// holds no 9.5 of a range up to 9.5, and 10 is past it.
template <class T>
T BoundOf(double bound, bool lower) {
  if constexpr (std::numeric_limits<T>::is_integer) {
    bound = lower ? std::ceil(bound) : std::floor(bound);
  }
  return NumberTraits<T>::FromDouble(bound);
}

template <class T>
Bounds<T> BoundsOf(const Field& field) {
  using Traits = NumberTraits<T>;
  Bounds<T> bounds;
  if (field.ops->lowest != nullptr && field.ops->highest != nullptr) {
    bounds.min = Traits::From(field.ops->lowest());
    bounds.max = Traits::From(field.ops->highest());
  }
  if (field.meta.min) {
    bounds.min = std::max(bounds.min, BoundOf<T>(*field.meta.min, true));
  }
  if (field.meta.max) {
    bounds.max = std::min(bounds.max, BoundOf<T>(*field.meta.max, false));
  }
  bounds.min = std::min(bounds.min, bounds.max);
  bounds.clamped =
      bounds.min != std::numeric_limits<T>::lowest() || bounds.max != std::numeric_limits<T>::max();
  return bounds;
}

// Clamped when asked. ImGui rounds a dragged floating-point value to what its format shows,
// which is right for the decimals of a step's grid but not for "%g", shown without a grid or
// for one too fine: that keeps only 6 significant digits.
ImGuiSliderFlags NumberFlags(const Field& field, bool clamp) {
  unsigned flags = clamp ? static_cast<unsigned>(ImGuiSliderFlags_AlwaysClamp) : 0U;
  if (!GridDecimals(field.meta)) {
    flags |= static_cast<unsigned>(ImGuiSliderFlags_NoRoundToFormat);
  }
  return static_cast<ImGuiSliderFlags>(flags);
}

template <class T>
bool EditNumber(const Field& field, describe::ArgBuffers& buffers) {
  using Traits = NumberTraits<T>;
  T value = Traits::From(field.Get());
  const Bounds<T> bounds = BoundsOf<T>(field);
  const std::string format = NumberFormat(field);
  bool edited = false;
  if (describe::ChooseControl(field) == describe::ControlHint::kSlider) {
    edited = ImGui::SliderScalar(kValueId, Traits::kType, &value, &bounds.min, &bounds.max,
                                 format.c_str(), NumberFlags(field, true));
  } else {
    const bool unsigned_type =
        std::numeric_limits<T>::is_integer && !std::numeric_limits<T>::is_signed;
    const bool clamp = bounds.clamped || unsigned_type;  // never below 0 for unsigned
    edited = ImGui::DragScalar(kValueId, Traits::kType, &value, DragSpeed(field.meta, field.kind),
                               clamp ? &bounds.min : nullptr, clamp ? &bounds.max : nullptr,
                               format.c_str(), NumberFlags(field, clamp));
  }
  ClaimTouchDrag();  // a finger drags the value, not the panel
  if (!edited) {
    return false;
  }
  if (field.meta.step) {
    value = Traits::FromDouble(SnapToStep(static_cast<double>(value), field.meta,
                                          static_cast<double>(bounds.min),
                                          static_cast<double>(bounds.max)));
  }
  return ApplyValue(field, Traits::To(value), buffers);
}

}  // namespace

bool DrawCheckbox(const Field& field, describe::ArgBuffers& buffers) {
  const FieldValue current = field.Get();
  const auto* held = std::get_if<bool>(&current);
  bool value = held != nullptr && *held;
  if (!ImGui::Checkbox(kValueId, &value)) {
    return false;
  }
  return ApplyValue(field, FieldValue(std::in_place_type<bool>, value), buffers);
}

bool DrawNumber(const Field& field, describe::ArgBuffers& buffers) {
  switch (field.kind) {
    case describe::FieldKind::kInt:
      return EditNumber<ImS64>(field, buffers);
    case describe::FieldKind::kUInt:
      return EditNumber<ImU64>(field, buffers);
    default:
      return EditNumber<double>(field, buffers);
  }
}

bool DrawVec2(const Field& field, describe::ArgBuffers& buffers) {
  const FieldValue current = field.Get();
  const auto* held = std::get_if<describe::Vec2>(&current);
  describe::Vec2 value = held != nullptr ? *held : describe::Vec2{};
  std::array<float, 2> components{value.x, value.y};
  const bool clamp = field.meta.min && field.meta.max;
  const float min = clamp ? FloatBound(*field.meta.min) : 0.0F;
  const float max = clamp ? FloatBound(*field.meta.max) : 0.0F;
  const std::string format = NumberFormat(field);
  const bool edited =
      ImGui::DragFloat2(kValueId, components.data(), DragSpeed(field.meta, field.kind), min, max,
                        format.c_str(), NumberFlags(field, clamp));
  ClaimTouchDrag();  // the component under the finger, as with the mouse
  if (!edited) {
    return false;
  }
  if (field.meta.step) {  // each on the grid, as a number field's value
    for (float& component : components) {
      component = static_cast<float>(
          SnapToStep(static_cast<double>(component), field.meta, -kFloatMax, kFloatMax));
    }
  }
  value = {.x = components[0], .y = components[1]};
  return ApplyValue(field, FieldValue(std::in_place_type<describe::Vec2>, value), buffers);
}

}  // namespace dsb::controls
