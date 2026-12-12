#include "dsb/describe/control_hint.h"

#include <limits>
#include <string_view>

namespace dsb::describe {
namespace {

// A slider for a full range that it can show, else a drag.
ControlHint NumberControl(const Field& field) noexcept {
  const FieldMeta& meta = field.meta;
  return meta.min && meta.max && SliderCanShow(field.kind, *meta.min, *meta.max)
             ? ControlHint::kSlider
             : ControlHint::kDrag;
}

ControlHint StringControl(const FieldMeta& meta) noexcept {
  if (meta.multiline) {
    return ControlHint::kMultiline;
  }
  return meta.options.empty() ? ControlHint::kText : ControlHint::kSuggest;
}

}  // namespace

// As doubles, 2^62 and 2^63 are the first values past ImGui's limits for 64-bit integers.
bool SliderCanShow(FieldKind kind, double min, double max) noexcept {
  constexpr double kTwoTo62 = 4611686018427387904.0;
  constexpr double kTwoTo63 = 9223372036854775808.0;
  constexpr double kHalfMaxDouble = std::numeric_limits<double>::max() / 2.0;
  switch (kind) {
    case FieldKind::kInt:
      return min >= -kTwoTo62 && max < kTwoTo62;
    case FieldKind::kUInt:
      return max < kTwoTo63;  // the minimum is held at 0 or above anyway
    default:
      return min >= -kHalfMaxDouble && max <= kHalfMaxDouble;
  }
}

ControlHint ChooseControl(const Field& field) noexcept {
  switch (field.kind) {
    case FieldKind::kBool:
      return ControlHint::kCheckbox;
    case FieldKind::kInt:
    case FieldKind::kUInt:
    case FieldKind::kFloat:
      return NumberControl(field);
    case FieldKind::kEnum:
      return ControlHint::kCombo;
    case FieldKind::kString:
      if (field.ops != nullptr && field.ops->text_expression != nullptr) {
        return ControlHint::kText;
      }
      return StringControl(field.meta);
    case FieldKind::kColor:
      return ControlHint::kColor;
    case FieldKind::kVec2:
      return ControlHint::kVec2;
    case FieldKind::kGroup:
      return ControlHint::kGroup;
    case FieldKind::kOptional:
      return ControlHint::kOptional;
    case FieldKind::kList:
      return ControlHint::kList;
  }
  return ControlHint::kText;
}

std::string_view ControlHintName(ControlHint hint) noexcept {
  switch (hint) {
    case ControlHint::kCheckbox:
      return "checkbox";
    case ControlHint::kSlider:
      return "slider";
    case ControlHint::kDrag:
      return "drag";
    case ControlHint::kCombo:
      return "combo";
    case ControlHint::kText:
      return "text";
    case ControlHint::kMultiline:
      return "multiline";
    case ControlHint::kSuggest:
      return "suggest";
    case ControlHint::kColor:
      return "color";
    case ControlHint::kVec2:
      return "vec2";
    case ControlHint::kGroup:
      return "group";
    case ControlHint::kOptional:
      return "optional";
    case ControlHint::kList:
      return "list";
  }
  return "text";
}

}  // namespace dsb::describe
