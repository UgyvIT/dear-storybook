#include "dsb/describe/field.h"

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

const Field* FieldTree::Find(std::string_view path) const {
  return FindIn(fields, path);
}

Field* FieldTree::Find(std::string_view path) {
  return FindIn(fields, path);
}

}  // namespace dsb::describe
