#pragma once

#include <cstddef>
#include <initializer_list>
#include <string_view>
#include <vector>

#include "dsb/describe/field.h"

namespace dsb::describe {

/// The chain returned by `v.field(name, member)` inside a Describe function:
///
///     v.field("maxWidth", p.maxWidth).range(0, 400).unit("px").doc("0 = no limit.");
///
/// Method names are lower case because they are part of the Describe contract that component
/// libraries write against without depending on DearStorybook. Value constraints (range, step,
/// unit, options, multiline, readonly) also apply to the elements of a list or optional field;
/// presentation (doc, label, hidden) applies to the field itself.
class FieldBuilder {
 public:
  FieldBuilder(std::vector<Field>& fields, std::size_t index) noexcept
      : fields_(&fields), index_(index) {}

  FieldBuilder& doc(std::string_view text);
  FieldBuilder& label(std::string_view text);
  FieldBuilder& hidden(bool on = true);
  FieldBuilder& range(double min, double max);
  FieldBuilder& step(double step);
  FieldBuilder& unit(std::string_view unit);
  FieldBuilder& multiline(bool on = true);
  FieldBuilder& options(std::initializer_list<std::string_view> values);
  FieldBuilder& readonly(bool on = true);

 private:
  [[nodiscard]] Field& Target() const { return (*fields_)[index_]; }

  // Applies a value constraint to the field and to the elements it wraps.
  template <class Fn>
  FieldBuilder& Constrain(const Fn& apply);

  std::vector<Field>* fields_;
  std::size_t index_;
};

}  // namespace dsb::describe
