#pragma once

#include <format>
#include <variant>

#include "dsb/base/expected.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/detail/scalar_ops.h"
#include "dsb/describe/field.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe::detail {

/// FieldOps::get for kinds without a single value (groups, and later optionals and lists).
[[nodiscard]] inline FieldValue GetNothing(const Field& /*field*/) {
  return std::monostate{};
}

/// FieldOps::set for the same kinds: their members or elements are set individually.
[[nodiscard]] inline Expected<void> SetNotScalar(const Field& field, const FieldValue& /*value*/,
                                                 ArgBuffers& /*buffers*/) {
  return MakeError(ErrorCode::kInvalidArgument,
                   std::format("'{}' is a {} field; set its members instead", field.name,
                               FieldKindName(field.kind)),
                   field.path);
}

/// FieldOps::get for colours (Color4) and 2D vectors (Vec2).
template <class T>
[[nodiscard]] FieldValue GetVector(const Field& field) {
  const T& value = Member<T>(field);
  if constexpr (Vec4Like<T>) {
    return Color4{value.x, value.y, value.z, value.w};
  } else {
    return Vec2{value.x, value.y};
  }
}

/// FieldOps::set for colours and 2D vectors.
template <class T>
[[nodiscard]] Expected<void> SetVector(const Field& field, const FieldValue& value,
                                       ArgBuffers& /*buffers*/) {
  T& target = Member<T>(field);
  if constexpr (Vec4Like<T>) {
    return WithAlternative<Color4>(field, value, [&target](const Color4& c) -> Expected<void> {
      target.x = c.r;
      target.y = c.g;
      target.z = c.b;
      target.w = c.a;
      return {};
    });
  } else {
    return WithAlternative<Vec2>(field, value, [&target](const Vec2& v) -> Expected<void> {
      target.x = v.x;
      target.y = v.y;
      return {};
    });
  }
}

}  // namespace dsb::describe::detail
