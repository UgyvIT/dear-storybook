#include "dsb/describe/control_hint.h"

namespace dsb::describe {
namespace {

ControlHint NumberControl(const FieldMeta& meta) noexcept {
  return meta.min.has_value() && meta.max.has_value() ? ControlHint::kSlider : ControlHint::kDrag;
}

ControlHint StringControl(const FieldMeta& meta) noexcept {
  if (meta.multiline) {
    return ControlHint::kMultiline;
  }
  return meta.options.empty() ? ControlHint::kText : ControlHint::kSuggest;
}

}  // namespace

ControlHint ChooseControl(const Field& field) noexcept {
  switch (field.kind) {
    case FieldKind::kBool:
      return ControlHint::kCheckbox;
    case FieldKind::kInt:
    case FieldKind::kUInt:
    case FieldKind::kFloat:
      return NumberControl(field.meta);
    case FieldKind::kEnum:
      return ControlHint::kCombo;
    case FieldKind::kString:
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
