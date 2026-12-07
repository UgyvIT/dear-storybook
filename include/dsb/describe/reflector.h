#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "dsb/base/json.h"
#include "dsb/base/type_name.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/detail/container_ops.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/field.h"
#include "dsb/describe/field_builder.h"
#include "dsb/describe/field_ops.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe {

/// The one templated visitor: a Describe function run with a Reflector produces a FieldTree
/// whose fields point into the props instance. Everything else (controls, JSON, schema,
/// snippets, docs) is plain runtime code over that tree.
class Reflector {
 public:
  /// `buffers` may be null: then elements of viewing spans are reflected read-only.
  Reflector(std::vector<Field>& out, std::string base_path, ArgBuffers* buffers = nullptr)
      : fields_(&out), base_path_(std::move(base_path)), buffers_(buffers) {}

  /// Called by Describe: v.field("maxWidth", p.maxWidth).range(0, 400);
  template <class T>
  FieldBuilder field(std::string_view name, T& member) {
    fields_->push_back(MakeFieldAt(name, JsonPointerAppend(base_path_, name), member, buffers_));
    return {*fields_, fields_->size() - 1};
  }

  /// Builds the field for `member` at `path`, including its children.
  template <class T>
  static Field MakeFieldAt(std::string_view name, std::string path, T& member, ArgBuffers* buffers);

  /// (Re)builds the children of `field`, which describes `member`.
  template <class T>
  static void ReflectChildren(Field& field, T& member, ArgBuffers* buffers);

 private:
  template <class T>
  static void ReflectElements(Field& field, T& list, ArgBuffers* buffers);

  std::vector<Field>* fields_;
  std::string base_path_;
  ArgBuffers* buffers_;
};

template <class T>
Field Reflector::MakeFieldAt(std::string_view name, std::string path, T& member,
                             ArgBuffers* buffers) {
  Field field;
  field.name = std::string(name);
  field.path = std::move(path);
  field.data = static_cast<void*>(&member);
  field.kind = FieldKindOf<T>();
  field.cpp_type = CppTypeName<T>();
  field.ops = &OpsFor<T>();
  ReflectChildren(field, member, buffers);
  return field;
}

template <class T>
void Reflector::ReflectChildren(Field& field, T& member, ArgBuffers* buffers) {
  if constexpr (Enumeration<T>) {
    field.enum_info = &EnumInfoOf<T>();
  } else if constexpr (OptionalType<T>) {
    if (member.has_value()) {
      field.children.push_back(MakeFieldAt(field.name, field.path, *member, buffers));
    }
  } else if constexpr (ListType<T>) {
    ReflectElements(field, member, buffers);
  } else if constexpr (FieldKindOf<T>() == FieldKind::kGroup) {
    Reflector nested(field.children, field.path, buffers);
    Describe(member, nested);
  }
}

template <class T>
void Reflector::ReflectElements(Field& field, T& list, ArgBuffers* buffers) {
  using Element = typename detail::ListTraits<T>::Element;
  bool writable = true;
  // A span views an array of the story's, const or not: its elements are copied into owned
  // storage before they are written, and are read-only where there is none.
  if constexpr (detail::ListTraits<T>::kIsSpan) {
    if (buffers != nullptr) {
      detail::MaterializeSpan(list, *buffers);  // elements now live in owned, mutable storage
    } else {
      writable = false;
    }
  }
  field.children.reserve(list.size());
  for (std::size_t i = 0; i < list.size(); ++i) {
    // Safe: either the storage is owned and mutable, or the element is marked read-only.
    auto& element = const_cast<Element&>(list[i]);  // NOLINT(cppcoreguidelines-pro-type-const-cast)
    const std::string index = std::to_string(i);
    Field child = MakeFieldAt(index, JsonPointerAppend(field.path, index), element, buffers);
    if (!writable) {
      MarkReadOnly(child);
    }
    field.children.push_back(std::move(child));
  }
}

template <class T>
void detail::RefreshChildren(Field& field, ArgBuffers* buffers) {
  field.children.clear();
  Reflector::ReflectChildren(field, Member<T>(field), buffers);
  PropagateValueConstraints(field);
}

template <class T>
const Field& detail::TypePrototype() {
  static T instance{};  // value-initialized: what an omitted designator or a new element gets
  static const Field kPrototype = Reflector::MakeFieldAt("", "", instance, nullptr);
  return kPrototype;
}

/// Reflects a props instance. The tree is valid while `props` lives and its structure (list
/// sizes, engaged optionals) does not change. Elements of viewing spans are read-only.
template <HasDescribe Props>
[[nodiscard]] FieldTree Reflect(Props& props) {
  FieldTree tree;
  tree.type_name = TypeName<Props>();
  Reflector reflector(tree.fields, "");
  Describe(props, reflector);
  return tree;
}

/// Reflects a props instance whose view-typed members may be written: spans are re-pointed at
/// storage owned by `buffers` so their elements become editable.
template <HasDescribe Props>
[[nodiscard]] FieldTree Reflect(Props& props, ArgBuffers& buffers) {
  FieldTree tree;
  tree.type_name = TypeName<Props>();
  Reflector reflector(tree.fields, "", &buffers);
  Describe(props, reflector);
  return tree;
}

}  // namespace dsb::describe
