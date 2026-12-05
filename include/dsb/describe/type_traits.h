#pragma once

#include <concepts>
#include <string>
#include <string_view>
#include <type_traits>

#include "dsb/base/type_name.h"

namespace dsb::describe {

/// The C++ field categories the reflector understands, as concepts. Classification order:
/// bool, signed and unsigned integers, floating point, enums, strings, then (in later layers)
/// colours, 2D vectors, optionals, lists and nested described structs.

template <class T>
concept Boolean = std::same_as<T, bool>;

template <class T>
concept CharacterType =
    std::same_as<T, char> || std::same_as<T, signed char> || std::same_as<T, unsigned char>
    || std::same_as<T, char8_t> || std::same_as<T, char16_t> || std::same_as<T, char32_t>
    || std::same_as<T, wchar_t>;

template <class T>
concept SignedInteger = std::signed_integral<T> && !CharacterType<T>;

template <class T>
concept UnsignedInteger = std::unsigned_integral<T> && !Boolean<T> && !CharacterType<T>;

template <class T>
concept Floating = std::floating_point<T>;

template <class T>
concept Enumeration = std::is_enum_v<T>;

/// Owning or viewing text. View types get their storage from ArgBuffers when written.
template <class T>
concept StringLike = std::same_as<T, std::string> || std::same_as<T, std::string_view>
                     || std::same_as<T, const char*>;

/// The spelling used in documentation tables for a field type.
template <class T>
[[nodiscard]] constexpr std::string_view CppTypeName() noexcept {
  if constexpr (std::same_as<T, std::string>) {
    return "std::string";
  } else if constexpr (std::same_as<T, std::string_view>) {
    return "std::string_view";
  } else if constexpr (std::same_as<T, const char*>) {
    return "const char*";
  } else if constexpr (Enumeration<T>) {
    return UnqualifiedName(TypeName<T>());
  } else {
    return TypeName<T>();
  }
}

}  // namespace dsb::describe
