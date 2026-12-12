#pragma once

#include <concepts>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "dsb/base/expected.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/field.h"
#include "dsb/describe/type_traits.h"

namespace dsb::describe::detail {

/// The live member a field points at.
template <class T>
[[nodiscard]] T& Member(const Field& field) noexcept {
  return *static_cast<T*>(field.data);
}

[[nodiscard]] inline Unexpected<Error> WrongAlternative(const Field& field) {
  return MakeError(
      ErrorCode::kInvalidArgument,
      std::format("Expected a {} value for '{}'", FieldKindName(field.kind), field.name),
      field.path);
}

/// The error for a value, as `written`, that the field's C++ type cannot hold.
[[nodiscard]] inline Unexpected<Error> OutOfRange(const Field& field, std::string_view written) {
  return MakeError(
      ErrorCode::kInvalidArgument,
      std::format("{} is out of range for '{}' ({})", written, field.name, field.cpp_type),
      field.path);
}

/// What an enum's values are checked and stored through: its underlying type, with a character
/// type, which std::in_range does not take, as the integer type of its size and signedness.
template <class E>
using EnumInteger = std::conditional_t<std::is_signed_v<std::underlying_type_t<E>>,
                                       std::make_signed_t<std::underlying_type_t<E>>,
                                       std::make_unsigned_t<std::underlying_type_t<E>>>;

template <class Target, class Source>
[[nodiscard]] Expected<void> AssignInteger(const Field& field, Target& target, Source value) {
  if (!std::in_range<Target>(value)) {
    return OutOfRange(field, std::format("{}", value));
  }
  target = static_cast<Target>(value);
  return {};
}

template <class Target>
[[nodiscard]] Expected<void> AssignFloating(const Field& field, Target& target, double value) {
  if constexpr (std::same_as<Target, float>) {
    const std::optional<float> narrowed = NarrowToFloat(value);
    if (!narrowed) {
      return OutOfRange(field, std::format("{}", value));
    }
    target = *narrowed;
  } else {
    static_assert(sizeof(Target) >= sizeof(double), "a double must fit in the target");
    target = static_cast<Target>(value);
  }
  return {};
}

/// FieldOps::get for bool, integers, floating point, enums and strings.
template <class T>
[[nodiscard]] FieldValue GetScalar(const Field& field) {
  const T& value = Member<T>(field);
  if constexpr (Boolean<T>) {
    return value;
  } else if constexpr (SignedInteger<T>) {
    return static_cast<std::int64_t>(value);
  } else if constexpr (UnsignedInteger<T>) {
    return static_cast<std::uint64_t>(value);
  } else if constexpr (std::same_as<T, float>) {
    return ShortestFloat(value);
  } else if constexpr (Floating<T>) {
    return static_cast<double>(value);
  } else if constexpr (Enumeration<T>) {
    return static_cast<std::int64_t>(static_cast<std::underlying_type_t<T>>(value));
  } else if constexpr (std::same_as<T, const char*>) {
    return std::string(value == nullptr ? "" : value);
  } else if constexpr (TextEncoded<T>) {
    return TextCodec<T>::Print(value);
  } else {
    static_assert(StringLike<T>);
    return std::string(value);
  }
}

/// FieldOps::lowest and highest for integers.
template <class T>
[[nodiscard]] FieldValue LowestInteger() {
  if constexpr (SignedInteger<T>) {
    return static_cast<std::int64_t>(std::numeric_limits<T>::lowest());
  } else {
    return std::uint64_t{0};
  }
}

template <class T>
[[nodiscard]] FieldValue HighestInteger() {
  if constexpr (SignedInteger<T>) {
    return static_cast<std::int64_t>(std::numeric_limits<T>::max());
  } else {
    return static_cast<std::uint64_t>(std::numeric_limits<T>::max());
  }
}

/// Calls `assign` with the value's `Alternative`, or reports that the value has the wrong type.
template <class Alternative, class Assign>
[[nodiscard]] Expected<void> WithAlternative(const Field& field, const FieldValue& value,
                                             const Assign& assign) {
  if (const Alternative* alternative = std::get_if<Alternative>(&value)) {
    return assign(*alternative);
  }
  return WrongAlternative(field);
}

/// FieldOps::set for the same types. The value must hold the alternative matching the kind.
template <class T>
[[nodiscard]] Expected<void> SetScalar(const Field& field, const FieldValue& value,
                                       ArgBuffers& buffers) {
  T& target = Member<T>(field);
  const auto store = [&target](auto&& v) -> Expected<void> {
    target = std::forward<decltype(v)>(v);
    return {};
  };
  if constexpr (Boolean<T>) {
    return WithAlternative<bool>(field, value, store);
  } else if constexpr (SignedInteger<T>) {
    return WithAlternative<std::int64_t>(
        field, value, [&](std::int64_t v) { return AssignInteger(field, target, v); });
  } else if constexpr (UnsignedInteger<T>) {
    return WithAlternative<std::uint64_t>(
        field, value, [&](std::uint64_t v) { return AssignInteger(field, target, v); });
  } else if constexpr (Floating<T>) {
    return WithAlternative<double>(field, value,
                                   [&](double v) { return AssignFloating(field, target, v); });
  } else if constexpr (Enumeration<T>) {
    static_assert(!std::same_as<std::underlying_type_t<T>, bool>,
                  "an enum with bool as its underlying type cannot be reflected");
    return WithAlternative<std::int64_t>(field, value, [&](std::int64_t v) -> Expected<void> {
      using Raw = EnumInteger<T>;
      Raw raw{};
      if constexpr (std::is_unsigned_v<Raw> && sizeof(Raw) == sizeof(std::int64_t)) {
        raw = static_cast<Raw>(v);  // GetScalar gives values past INT64_MAX as their bits
      } else if (auto assigned = AssignInteger(field, raw, v); !assigned) {
        return assigned;
      }
      target = static_cast<T>(raw);
      return {};
    });
  } else if constexpr (TextEncoded<T>) {
    return WithAlternative<std::string>(field, value,
                                        [&](const std::string& text) -> Expected<void> {
                                          auto parsed = TextCodec<T>::Parse(text);
                                          if (!parsed) {
                                            auto error = std::move(parsed).error();
                                            error.context = field.path;
                                            return Unexpected(std::move(error));
                                          }
                                          return store(std::move(*parsed));
                                        });
  } else if constexpr (std::same_as<T, std::string>) {
    return WithAlternative<std::string>(field, value, store);
  } else if constexpr (std::same_as<T, std::string_view>) {
    return WithAlternative<std::string>(field, value, [&](const std::string& v) {
      return store(buffers.StoreString(field.data, v));
    });
  } else {
    static_assert(std::same_as<T, const char*>);
    return WithAlternative<std::string>(field, value, [&](const std::string& v) -> Expected<void> {
      // A null pointer reads as "": when "" comes back, it stays null, which components may
      // tell apart from an empty string.
      if (v.empty() && target == nullptr) {
        return {};
      }
      return store(buffers.StoreCString(field.data, v));
    });
  }
}

}  // namespace dsb::describe::detail
