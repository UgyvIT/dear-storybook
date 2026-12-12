#pragma once

#include "dsb/describe/detail/composite_ops.h"
#include "dsb/describe/detail/container_ops.h"
#include "dsb/describe/detail/container_traits.h"
#include "dsb/describe/detail/scalar_ops.h"
#include "dsb/describe/field.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe {

namespace detail {
/// Re-reflects the children of a container field; defined in reflector.h.
template <class T>
void RefreshChildren(Field& field, ArgBuffers* buffers);
/// A field describing a value-initialized T; defined in reflector.h.
template <class T>
const Field& TypePrototype();
}  // namespace detail

/// Types held in a single editable value.
template <class T>
concept ReflectableScalar =
    Boolean<T> || SignedInteger<T> || UnsignedInteger<T> || Floating<T> || Enumeration<T>
    || StringLike<T> || TextEncoded<T> || Vec4Like<T> || Vec2Like<T>;

/// True for every C++ type the reflector can describe.
template <class T>
concept Reflectable = ReflectableScalar<T> || HasDescribe<T> || OptionalType<T> || ListType<T>;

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
  } else if constexpr (StringLike<T> || TextEncoded<T>) {
    return FieldKind::kString;
  } else if constexpr (Vec4Like<T>) {
    return FieldKind::kColor;
  } else if constexpr (Vec2Like<T>) {
    return FieldKind::kVec2;
  } else if constexpr (OptionalType<T>) {
    return FieldKind::kOptional;
  } else if constexpr (ListType<T>) {
    return FieldKind::kList;
  } else if constexpr (HasDescribe<T>) {
    return FieldKind::kGroup;
  } else {
    static_assert(Reflectable<T>,
                  "DearStorybook cannot describe this member type. Supported: bool, integers, "
                  "floating point, enums, std::string, std::string_view, const char*, colours "
                  "(x, y, z, w floats), 2D vectors (x, y floats), structs with Describe(), "
                  "types with TextCodec, std::optional, std::vector and std::span of those.");
    return FieldKind::kBool;
  }
}

/// The type-erased operations for T, one static instance per type.
template <class T>
[[nodiscard]] const FieldOps& OpsFor() noexcept {
  if constexpr (FieldKindOf<T>() == FieldKind::kGroup) {
    static constexpr FieldOps kOps{
        .get = &detail::GetNothing,
        .set = &detail::SetNotScalar,
        .refresh_children = &detail::RefreshChildren<T>,
        .type_prototype = &detail::TypePrototype<T>,
    };
    return kOps;
  } else if constexpr (OptionalType<T>) {
    static constexpr FieldOps kOps{
        .get = &detail::GetNothing,
        .set = &detail::SetNotScalar,
        .is_engaged = &detail::IsEngaged<T>,
        .set_engaged = &detail::SetEngaged<T>,
        .refresh_children = &detail::RefreshChildren<T>,
        .element_prototype = &detail::TypePrototype<detail::ContainerElement<T>>,
    };
    return kOps;
  } else if constexpr (ListType<T>) {
    static constexpr FieldOps kOps{
        .get = &detail::GetNothing,
        .set = &detail::SetNotScalar,
        .size = &detail::ListSize<T>,
        .resize = &detail::ResizeList<T>,
        .refresh_children = &detail::RefreshChildren<T>,
        .element_prototype = &detail::TypePrototype<detail::ContainerElement<T>>,
    };
    return kOps;
  } else if constexpr (TextEncoded<T>) {
    static constexpr FieldOps kOps{
        .get = &detail::GetScalar<T>,
        .set = &detail::SetScalar<T>,
        .text_expression =
            [](std::string_view literal) { return TextCodec<T>::Expression(literal); },
    };
    return kOps;
  } else if constexpr (SignedInteger<T> || UnsignedInteger<T>) {
    static constexpr FieldOps kOps{
        .get = &detail::GetScalar<T>,
        .set = &detail::SetScalar<T>,
        .lowest = &detail::LowestInteger<T>,
        .highest = &detail::HighestInteger<T>,
    };
    return kOps;
  } else if constexpr (Vec4Like<T> || Vec2Like<T>) {
    static constexpr FieldOps kOps{
        .get = &detail::GetVector<T>,
        .set = &detail::SetVector<T>,
    };
    return kOps;
  } else {
    static constexpr FieldOps kOps{
        .get = &detail::GetScalar<T>,
        .set = &detail::SetScalar<T>,
    };
    return kOps;
  }
}

}  // namespace dsb::describe
