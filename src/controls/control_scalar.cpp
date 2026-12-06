#include "control_scalar.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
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
  static ImS64 FromDouble(double value) { return static_cast<ImS64>(std::llround(value)); }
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
  static ImU64 FromDouble(double value) {
    return value <= 0.0 ? 0 : static_cast<ImU64>(std::llround(value));
  }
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

// The range a control enforces: the field's bounds, the type's limits for a missing one.
template <class T>
struct Bounds {
  T min = std::numeric_limits<T>::lowest();
  T max = std::numeric_limits<T>::max();
  bool clamped = false;  // whether the field has any bound
};

template <class T>
Bounds<T> BoundsOf(const describe::FieldMeta& meta) {
  Bounds<T> bounds;
  if (meta.min) {
    bounds.min = NumberTraits<T>::FromDouble(*meta.min);
    bounds.clamped = true;
  }
  if (meta.max) {
    bounds.max = NumberTraits<T>::FromDouble(*meta.max);
    bounds.clamped = true;
  }
  return bounds;
}

template <class T>
bool EditNumber(const Field& field, describe::ArgBuffers& buffers) {
  using Traits = NumberTraits<T>;
  T value = Traits::From(field.Get());
  const Bounds<T> bounds = BoundsOf<T>(field.meta);
  const std::string format = NumberFormat(field);
  bool edited = false;
  if (describe::ChooseControl(field) == describe::ControlHint::kSlider) {
    edited = ImGui::SliderScalar(kValueId, Traits::kType, &value, &bounds.min, &bounds.max,
                                 format.c_str(), ImGuiSliderFlags_AlwaysClamp);
  } else {
    const bool unsigned_type =
        std::numeric_limits<T>::is_integer && !std::numeric_limits<T>::is_signed;
    const bool clamp = bounds.clamped || unsigned_type;  // never below 0 for unsigned
    edited = ImGui::DragScalar(kValueId, Traits::kType, &value, DragSpeed(field.meta, field.kind),
                               clamp ? &bounds.min : nullptr, clamp ? &bounds.max : nullptr,
                               format.c_str(),
                               clamp ? ImGuiSliderFlags_AlwaysClamp : ImGuiSliderFlags_None);
  }
  ClaimTouchDrag();  // a finger drags the value, not the panel
  if (!edited) {
    return false;
  }
  if (field.meta.step) {
    value = Traits::FromDouble(SnapToStep(static_cast<double>(value), field.meta));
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
  const auto min = clamp ? static_cast<float>(*field.meta.min) : 0.0F;
  const auto max = clamp ? static_cast<float>(*field.meta.max) : 0.0F;
  const std::string format = NumberFormat(field);
  const bool edited = ImGui::DragFloat2(
      kValueId, components.data(), DragSpeed(field.meta, field.kind), min, max, format.c_str(),
      clamp ? ImGuiSliderFlags_AlwaysClamp : ImGuiSliderFlags_None);
  ClaimTouchDrag();  // the component under the finger, as with the mouse
  if (!edited) {
    return false;
  }
  value = {.x = components[0], .y = components[1]};
  return ApplyValue(field, FieldValue(std::in_place_type<describe::Vec2>, value), buffers);
}

}  // namespace dsb::controls
