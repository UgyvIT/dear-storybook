#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/describe/field_kind.h"
#include "dsb/describe/field_meta.h"
#include "dsb/describe/field_value.h"

namespace dsb::describe {

class ArgBuffers;
struct EnumInfo;
struct Field;

/// Type-erased operations for one C++ field type. One static instance exists per type; the
/// entries a kind does not need stay null.
struct FieldOps {
  /// Reads a scalar value (monostate for groups, optionals and lists).
  FieldValue (*get)(const Field& field) = nullptr;
  /// Writes a scalar value; fails if the value has the wrong alternative or does not fit the C++
  /// type. View-typed strings are stored in `buffers`.
  Expected<void> (*set)(const Field& field, const FieldValue& value, ArgBuffers& buffers) = nullptr;
  /// kOptional: whether a value is present, and engaging (default value) or resetting it.
  bool (*is_engaged)(const Field& field) = nullptr;
  void (*set_engaged)(const Field& field, bool engaged) = nullptr;
  /// kList: element count and resizing (new elements are value-initialized).
  std::size_t (*size)(const Field& field) = nullptr;
  void (*resize)(const Field& field, std::size_t size, ArgBuffers& buffers) = nullptr;
  /// Containers: rebuilds `field.children` after a structural change (resize, engage), with
  /// the field's value constraints propagated to the new elements.
  void (*refresh_children)(Field& field, ArgBuffers* buffers) = nullptr;
  /// kOptional and kList: a field describing a value-initialized element, so schemas, docs and
  /// controls know the element type even when the container is empty. It points at shared
  /// static storage: read it, never write through it.
  const Field& (*element_prototype)() = nullptr;
  /// kGroup: a field describing a value-initialized instance of the struct, i.e. the values its
  /// members take when a designated initializer omits them. Same storage rules as above.
  const Field& (*type_prototype)() = nullptr;
  /// kInt and kUInt: the lowest and highest values of the C++ type, as Get gives them (int64 or
  /// uint64). Set refuses anything past them, so controls stop there.
  FieldValue (*lowest)() = nullptr;
  FieldValue (*highest)() = nullptr;
  /// A custom string field wraps the escaped literal in an expression of its own type.
  std::string (*text_expression)(std::string_view literal) = nullptr;
};

/// One reflected props field: its description and a typed handle to the live member.
///
/// Fields form a tree: group members, the value of an engaged optional, and list elements are
/// children. Fields point into a props instance and are invalidated by structural changes
/// (resizing a list, engaging an optional); reflect again afterwards.
struct Field {
  std::string name{};  ///< Member name as given to v.field(), e.g. "maxWidth".
  std::string path{};  ///< JSON pointer from the props root, e.g. "/columns/2/title".
  FieldKind kind = FieldKind::kBool;
  std::string_view cpp_type{};  ///< Spelling for code snippets, e.g. "float", "Tone".
  FieldMeta meta{};
  void* data = nullptr;  ///< Address of the member inside the props instance.
  const FieldOps* ops = nullptr;
  const EnumInfo* enum_info = nullptr;  ///< Set for kEnum.
  std::vector<Field> children{};

  [[nodiscard]] FieldValue Get() const { return ops->get(*this); }
  [[nodiscard]] Expected<void> Set(const FieldValue& value, ArgBuffers& buffers) const {
    return ops->set(*this, value, buffers);
  }
  /// The label to display: meta.label, or the field name.
  [[nodiscard]] std::string_view DisplayLabel() const {
    return meta.label.empty() ? std::string_view(name) : std::string_view(meta.label);
  }
};

/// Marks a field and all of its descendants read-only.
void MarkReadOnly(Field& field);

/// Copies the field's value constraints (range, step, unit, options, multiline) to the elements
/// it wraps (list elements and optional values that are not groups), recursively. A read-only
/// container makes all of its descendants read-only.
void PropagateValueConstraints(Field& field);

/// The prototype element of an optional or list field (see FieldOps::element_prototype) with
/// the container's value constraints applied: what a newly added element looks like.
[[nodiscard]] Field ElementPrototypeOf(const Field& container);

/// The reflected fields of one props instance.
struct FieldTree {
  std::string_view type_name{};  ///< Qualified props type name, e.g. "demo::ui::StatusBadgeProps".
  std::vector<Field> fields{};

  /// The field at a JSON pointer ("/footer/primaryLabel"), or null.
  [[nodiscard]] const Field* Find(std::string_view path) const;
  [[nodiscard]] Field* Find(std::string_view path);
};

}  // namespace dsb::describe
