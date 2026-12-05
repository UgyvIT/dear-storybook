#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <type_traits>
#include <vector>

namespace dsb::describe::detail {

/// std::optional<U>: true, and its value type as Element.
template <class T>
struct OptionalTraits : std::false_type {};
template <class U>
struct OptionalTraits<std::optional<U>> : std::true_type {
  using Element = U;
};

/// Lists: std::vector<U> (owning) and std::span<const U> / std::span<U> (viewing; written
/// spans are re-pointed at storage owned by ArgBuffers).
template <class T>
struct ListTraits : std::false_type {};
template <class U, class Allocator>
struct ListTraits<std::vector<U, Allocator>> : std::true_type {
  using Element = U;
  static constexpr bool kIsSpan = false;
  static constexpr bool kHasConstElements = false;
  static_assert(!std::is_same_v<U, bool>,
                "std::vector<bool> has no addressable elements; use std::vector<char> or a span");
};
template <class U>
struct ListTraits<std::span<U, std::dynamic_extent>> : std::true_type {
  using Element = std::remove_const_t<U>;
  static constexpr bool kIsSpan = true;
  static constexpr bool kHasConstElements = std::is_const_v<U>;
};

/// The value type of an optional or the element type of a list.
template <class T>
using ContainerElement = typename std::conditional_t<OptionalTraits<T>::value, OptionalTraits<T>,
                                                     ListTraits<T>>::Element;

}  // namespace dsb::describe::detail

namespace dsb::describe {

template <class T>
concept OptionalType = detail::OptionalTraits<T>::value;

template <class T>
concept ListType = detail::ListTraits<T>::value;

}  // namespace dsb::describe
