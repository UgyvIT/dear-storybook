#pragma once

#include <concepts>
#include <string>
#include <string_view>
#include <type_traits>

#include "dsb/base/expected.h"
#include "dsb/base/type_name.h"
#include "dsb/describe/detail/container_traits.h"

namespace dsb::describe {

/// The C++ field categories the reflector understands, as concepts. Classification order:
/// bool, signed and unsigned integers, floating point, enums, strings, then (in later layers)
/// colours, 2D vectors, optionals, lists and nested described structs.

template <class T>
concept Boolean = std::same_as<T, bool>;

/// Character types are text, not numbers, and are not reflected. signed char and unsigned char
/// are std::int8_t and std::uint8_t in practice, so they count as integers.
template <class T>
concept CharacterType =
    std::same_as<T, char> || std::same_as<T, char8_t> || std::same_as<T, char16_t>
    || std::same_as<T, char32_t> || std::same_as<T, wchar_t>;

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

/// Four float members x, y, z, w: ImVec4 and look-alikes, presented as an RGBA colour.
template <class T>
concept Vec4Like = requires {
  requires std::same_as<decltype(T::x), float>;
  requires std::same_as<decltype(T::y), float>;
  requires std::same_as<decltype(T::z), float>;
  requires std::same_as<decltype(T::w), float>;
};

/// Two float members x, y (and no z): ImVec2 and look-alikes.
template <class T>
concept Vec2Like = requires {
  requires std::same_as<decltype(T::x), float>;
  requires std::same_as<decltype(T::y), float>;
} && !requires { T::z; };

class Reflector;

/// A struct with a Describe(T&, V&) function found by argument-dependent lookup: props types
/// and nested groups. The component library writes it without depending on DearStorybook.
template <class T>
concept HasDescribe = requires(T& value, Reflector& visitor) { Describe(value, visitor); };

/// Specialize for an owned application value with a reversible, single-line representation.
/// Expression receives an escaped C++ literal. See docs/writing-components.md.
template <class T>
struct TextCodec;

template <class T>
concept TextEncoded =
    std::is_class_v<T> && !StringLike<T> && !OptionalType<T> && !ListType<T> && !HasDescribe<T>
    && !Vec2Like<T> && !Vec4Like<T> && requires(const T& value, std::string_view text) {
         { TextCodec<T>::Print(value) } -> std::same_as<std::string>;
         { TextCodec<T>::Parse(text) } -> std::same_as<Expected<T>>;
         { TextCodec<T>::Expression(text) } -> std::same_as<std::string>;
       };

namespace detail {

/// `type` made const: "const Column", but "const char* const", since a const in front of a
/// pointer type would make what it points at const instead.
[[nodiscard]] inline std::string ConstTypeName(std::string_view type) {
  return type.ends_with('*') ? std::string(type) + " const" : "const " + std::string(type);
}

}  // namespace detail

/// The spelling used in documentation tables and messages for a field type: "float", "Tone",
/// "std::string_view", "std::vector<Column>", "std::optional<float>".
template <class T>
[[nodiscard]] std::string_view CppTypeName() {
  if constexpr (std::same_as<T, std::string>) {
    return "std::string";
  } else if constexpr (std::same_as<T, std::string_view>) {
    return "std::string_view";
  } else if constexpr (std::same_as<T, const char*>) {
    return "const char*";
  } else if constexpr (Enumeration<T> || HasDescribe<T> || Vec4Like<T> || Vec2Like<T>) {
    return UnqualifiedName(TypeName<T>());
  } else if constexpr (OptionalType<T>) {
    static const std::string kName =
        "std::optional<" + std::string(CppTypeName<detail::ContainerElement<T>>()) + ">";
    return kName;
  } else if constexpr (ListType<T>) {
    using Traits = detail::ListTraits<T>;
    const std::string_view element = CppTypeName<typename Traits::Element>();
    static const std::string kName =
        std::string(Traits::kIsSpan ? "std::span<" : "std::vector<")
        + (Traits::kHasConstElements ? detail::ConstTypeName(element) : std::string(element)) + ">";
    return kName;
  } else {
    return TypeName<T>();
  }
}

}  // namespace dsb::describe
