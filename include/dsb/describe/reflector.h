#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/json.h"
#include "dsb/base/type_name.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/field.h"
#include "dsb/describe/field_builder.h"
#include "dsb/describe/field_ops.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe {

class Reflector;

/// A props type (or nested struct) with a Describe(T&, V&) function found by argument-dependent
/// lookup. The component library writes it without depending on DearStorybook.
template <class T>
concept HasDescribe = requires(T& value, Reflector& visitor) { Describe(value, visitor); };

/// The one templated visitor: a Describe function run with a Reflector produces a FieldTree
/// whose fields point into the props instance. Everything else (controls, JSON, schema,
/// snippets, docs) is plain runtime code over that tree.
class Reflector {
 public:
  Reflector(std::vector<Field>& out, std::string base_path)
      : fields_(&out), base_path_(std::move(base_path)) {}

  /// Called by Describe: v.field("maxWidth", p.maxWidth).range(0, 400);
  template <class T>
  FieldBuilder field(std::string_view name, T& member) {
    fields_->push_back(MakeField(name, member));
    return {*fields_, fields_->size() - 1};
  }

  /// Builds the field for `member` at `path` (also used for list elements and optional values).
  template <class T>
  static Field MakeFieldAt(std::string_view name, std::string path, T& member);

 private:
  template <class T>
  Field MakeField(std::string_view name, T& member) {
    return MakeFieldAt(name, JsonPointerAppend(base_path_, name), member);
  }

  std::vector<Field>* fields_;
  std::string base_path_;
};

template <class T>
Field Reflector::MakeFieldAt(std::string_view name, std::string path, T& member) {
  Field field;
  field.name = std::string(name);
  field.path = std::move(path);
  field.data = static_cast<void*>(&member);
  field.kind = FieldKindOf<T>();
  field.cpp_type = CppTypeName<T>();
  field.ops = &OpsFor<T>();
  if constexpr (Enumeration<T>) {
    field.enum_info = &EnumInfoOf<T>();
  }
  return field;
}

/// Reflects a props instance. The tree is valid while `props` lives and its structure (list
/// sizes, engaged optionals) does not change.
template <HasDescribe Props>
[[nodiscard]] FieldTree Reflect(Props& props) {
  FieldTree tree;
  tree.type_name = TypeName<Props>();
  Reflector reflector(tree.fields, "");
  Describe(props, reflector);
  return tree;
}

}  // namespace dsb::describe
