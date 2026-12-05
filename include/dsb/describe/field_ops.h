#pragma once

#include "dsb/describe/detail/scalar_ops.h"
#include "dsb/describe/field.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe {

/// True for every C++ type the reflector can describe.
template <class T>
concept ReflectableScalar = Boolean<T> || SignedInteger<T> || UnsignedInteger<T> || Floating<T>
                            || Enumeration<T> || StringLike<T>;

/// The FieldKind a C++ member type maps to.
template <class T>
[[nodiscard]] constexpr FieldKind FieldKindOf() noexcept {
  if constexpr (Boolean<T>) {
    return FieldKind::kBool;
  } else if constexpr (SignedInteger<T>) {
    return FieldKind::kInt;
  } else if constexpr (UnsignedInteger<T>) {
    return FieldKind::kUInt;
  } else if constexpr (Floating<T>) {
    return FieldKind::kFloat;
  } else if constexpr (Enumeration<T>) {
    return FieldKind::kEnum;
  } else if constexpr (StringLike<T>) {
    return FieldKind::kString;
  } else {
    static_assert(ReflectableScalar<T>,
                  "DearStorybook cannot describe this member type. Supported: bool, integers, "
                  "floating point, enums, std::string, std::string_view, const char*.");
    return FieldKind::kBool;
  }
}

/// The type-erased operations for T, one static instance per type.
template <class T>
[[nodiscard]] const FieldOps& OpsFor() noexcept {
  static constexpr FieldOps kOps{
      .get = &detail::GetScalar<T>,
      .set = &detail::SetScalar<T>,
  };
  return kOps;
}

}  // namespace dsb::describe
