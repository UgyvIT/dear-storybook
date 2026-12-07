#include "dsb/describe/field.h"

#include <string_view>
#include <utility>

namespace dsb::describe {
namespace {

// Works for const and mutable trees: returns `const Field*` or `Field*` accordingly.
template <class Fields>
auto FindIn(Fields& fields, std::string_view path) -> decltype(fields.data()) {
  for (auto& field : fields) {
    if (field.path == path) {
      return &field;
    }
    // Children's paths extend their parent's path, so only descend into a matching prefix.
    if (path.starts_with(field.path) && path.size() > field.path.size()
        && path[field.path.size()] == '/') {
      if (auto* found = FindIn(field.children, path)) {
        return found;
      }
    }
  }
  return nullptr;
}

}  // namespace

std::string_view FieldKindName(FieldKind kind) noexcept {
  switch (kind) {
    case FieldKind::kBool:
      return "bool";
    case FieldKind::kInt:
      return "int";
    case FieldKind::kUInt:
      return "uint";
    case FieldKind::kFloat:
      return "float";
    case FieldKind::kEnum:
      return "enum";
    case FieldKind::kString:
      return "string";
    case FieldKind::kColor:
      return "color";
    case FieldKind::kVec2:
      return "vec2";
    case FieldKind::kGroup:
      return "group";
    case FieldKind::kOptional:
      return "optional";
    case FieldKind::kList:
      return "list";
  }
  return "bool";
}

void MarkReadOnly(Field& field) {
  field.meta.read_only = true;
  for (Field& child : field.children) {
    MarkReadOnly(child);
  }
}

void PropagateValueConstraints(Field& field) {
  if (field.kind != FieldKind::kList && field.kind != FieldKind::kOptional) {
    return;
  }
  for (Field& child : field.children) {
    if (field.meta.read_only) {
      MarkReadOnly(child);
    }
    if (child.kind == FieldKind::kGroup) {
      continue;
    }
    child.meta.min = field.meta.min;
    child.meta.max = field.meta.max;
    child.meta.step = field.meta.step;
    child.meta.unit = field.meta.unit;
    child.meta.options = field.meta.options;
    child.meta.multiline = field.meta.multiline;
    PropagateValueConstraints(child);
  }
}

Field ElementPrototypeOf(const Field& container) {
  Field wrapper;
  wrapper.kind = container.kind;
  wrapper.meta = container.meta;
  wrapper.meta.read_only = false;  // describes the element type, not this instance
  wrapper.children.push_back(container.ops->element_prototype());
  PropagateValueConstraints(wrapper);
  return std::move(wrapper.children.front());
}

const Field* FieldTree::Find(std::string_view path) const {
  return FindIn(fields, path);
}

Field* FieldTree::Find(std::string_view path) {
  return FindIn(fields, path);
}

}  // namespace dsb::describe
