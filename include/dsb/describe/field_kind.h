#pragma once

#include <string_view>

namespace dsb::describe {

/// How a props field is presented and serialized. Every C++ field type maps to exactly one kind.
enum class FieldKind {
  kBool,      ///< bool
  kInt,       ///< signed integers
  kUInt,      ///< unsigned integers
  kFloat,     ///< float, double
  kEnum,      ///< enumerations, by name
  kString,    ///< std::string, std::string_view, const char*
  kColor,     ///< four floats x, y, z, w (ImVec4 and look-alikes), RGBA in 0..1
  kVec2,      ///< two floats x, y (ImVec2 and look-alikes)
  kGroup,     ///< a nested struct with its own Describe
  kOptional,  ///< std::optional<T>
  kList,      ///< std::vector<T>, std::span<const T>
};

/// Stable lower-case name: "bool", "int", "uint", "float", "enum", "string", "color", "vec2",
/// "group", "optional", "list".
[[nodiscard]] std::string_view FieldKindName(FieldKind kind) noexcept;

/// True for kinds that hold a single editable value (everything except group, optional, list).
[[nodiscard]] constexpr bool IsScalarKind(FieldKind kind) noexcept {
  return kind != FieldKind::kGroup && kind != FieldKind::kOptional && kind != FieldKind::kList;
}

}  // namespace dsb::describe
