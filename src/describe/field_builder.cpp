#include "dsb/describe/field_builder.h"

#include <initializer_list>
#include <string_view>

namespace dsb::describe {
namespace {

// Lists and optionals wrap element fields that inherit value constraints; groups do not (their
// members have their own Describe).
template <class Fn>
void ApplyToValueFields(Field& field, const Fn& apply) {
  apply(field.meta);
  if (field.kind == FieldKind::kList || field.kind == FieldKind::kOptional) {
    for (Field& child : field.children) {
      if (child.kind != FieldKind::kGroup) {
        ApplyToValueFields(child, apply);
      }
    }
  }
}

}  // namespace

template <class Fn>
FieldBuilder& FieldBuilder::Constrain(const Fn& apply) {
  ApplyToValueFields(Target(), apply);
  return *this;
}

FieldBuilder& FieldBuilder::doc(std::string_view text) {
  Target().meta.doc = text;
  return *this;
}

FieldBuilder& FieldBuilder::label(std::string_view text) {
  Target().meta.label = text;
  return *this;
}

FieldBuilder& FieldBuilder::hidden(bool on) {
  Target().meta.hidden = on;
  return *this;
}

FieldBuilder& FieldBuilder::range(double min, double max) {
  return Constrain([min, max](FieldMeta& meta) {
    meta.min = min;
    meta.max = max;
  });
}

FieldBuilder& FieldBuilder::step(double step) {
  return Constrain([step](FieldMeta& meta) { meta.step = step; });
}

FieldBuilder& FieldBuilder::unit(std::string_view unit) {
  return Constrain([unit](FieldMeta& meta) { meta.unit = unit; });
}

FieldBuilder& FieldBuilder::multiline(bool on) {
  return Constrain([on](FieldMeta& meta) { meta.multiline = on; });
}

FieldBuilder& FieldBuilder::options(std::initializer_list<std::string_view> values) {
  return Constrain(
      [values](FieldMeta& meta) { meta.options.assign(values.begin(), values.end()); });
}

FieldBuilder& FieldBuilder::readonly(bool on) {
  if (on) {
    MarkReadOnly(Target());  // a read-only group or list cannot change any of its members
  } else {
    Target().meta.read_only = false;
  }
  return *this;
}

}  // namespace dsb::describe
