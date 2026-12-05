#pragma once

#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "dsb/base/error.h"

namespace dsb {

namespace detail {

/// Terminates the process after an Expected was accessed in the wrong state. That is a
/// programming error, never a user error, so it is not reported through Error.
[[noreturn]] void ExpectedAccessFailure(const char* what) noexcept;

}  // namespace detail

/// Wraps an error to construct a failed Expected; the C++20 counterpart of std::unexpected.
template <class E>
class Unexpected {
 public:
  explicit Unexpected(E error) : error_(std::move(error)) {}

  [[nodiscard]] E& error() & noexcept { return error_; }
  [[nodiscard]] const E& error() const& noexcept { return error_; }
  [[nodiscard]] E&& error() && noexcept { return std::move(error_); }

 private:
  E error_;
};

template <class E>
Unexpected(E) -> Unexpected<E>;

namespace detail {

template <class T>
struct IsUnexpected : std::false_type {};
template <class E>
struct IsUnexpected<Unexpected<E>> : std::true_type {};

}  // namespace detail

/// Either a value of type T or an error of type E: the subset of C++23 std::expected that
/// DearStorybook needs. Fallible functions return it instead of throwing across module
/// boundaries. Accessing the wrong alternative terminates the process.
template <class T, class E = Error>
class [[nodiscard]] Expected {
  static_assert(!std::is_reference_v<T>, "Expected<T&> is not supported");

 public:
  using value_type = T;
  using error_type = E;

  /// Implicit construction from a value, as with std::expected.
  template <class U = T>
    requires(std::is_constructible_v<T, U&&> && !std::is_same_v<std::remove_cvref_t<U>, Expected>
             && !detail::IsUnexpected<std::remove_cvref_t<U>>::value)
  Expected(U&& value)  // NOLINT(*-explicit-constructor,bugprone-forwarding-reference-overload)
      : storage_(std::in_place_index<0>, std::forward<U>(value)) {}

  /// Implicit construction from an error.
  template <class G>
    requires std::is_constructible_v<E, G&&>
  Expected(Unexpected<G> error)  // NOLINT(*-explicit-constructor): implicit like std::expected
      : storage_(std::in_place_index<1>, std::move(error).error()) {}

  [[nodiscard]] bool has_value() const noexcept { return storage_.index() == 0; }
  explicit operator bool() const noexcept { return has_value(); }

  [[nodiscard]] T& value() & {
    Check(true);
    return std::get<0>(storage_);
  }
  [[nodiscard]] const T& value() const& {
    Check(true);
    return std::get<0>(storage_);
  }
  [[nodiscard]] T&& value() && {
    Check(true);
    return std::get<0>(std::move(storage_));
  }

  [[nodiscard]] E& error() & {
    Check(false);
    return std::get<1>(storage_);
  }
  [[nodiscard]] const E& error() const& {
    Check(false);
    return std::get<1>(storage_);
  }
  [[nodiscard]] E&& error() && {
    Check(false);
    return std::get<1>(std::move(storage_));
  }

  T* operator->() { return &value(); }
  const T* operator->() const { return &value(); }
  T& operator*() & { return value(); }
  const T& operator*() const& { return value(); }
  T&& operator*() && { return std::move(*this).value(); }

  /// The value, or `fallback` converted to T when this holds an error.
  template <class U>
  [[nodiscard]] T value_or(U&& fallback) const& {
    return has_value() ? std::get<0>(storage_) : static_cast<T>(std::forward<U>(fallback));
  }
  template <class U>
  [[nodiscard]] T value_or(U&& fallback) && {
    return has_value() ? std::get<0>(std::move(storage_))
                       : static_cast<T>(std::forward<U>(fallback));
  }

 private:
  void Check(bool want_value) const noexcept {
    if (has_value() != want_value) {
      detail::ExpectedAccessFailure(want_value ? "value() called on an Expected holding an error"
                                               : "error() called on an Expected holding a value");
    }
  }

  std::variant<T, E> storage_;
};

/// Expected<void>: success carries no value. A default-constructed instance is a success.
template <class E>
class [[nodiscard]] Expected<void, E> {
 public:
  using value_type = void;
  using error_type = E;

  Expected() noexcept = default;

  template <class G>
    requires std::is_constructible_v<E, G&&>
  Expected(Unexpected<G> error)  // NOLINT(*-explicit-constructor): implicit like std::expected
      : error_(std::in_place, std::move(error).error()) {}

  [[nodiscard]] bool has_value() const noexcept { return !error_.has_value(); }
  explicit operator bool() const noexcept { return has_value(); }

  /// Checks that this is a success; terminates otherwise.
  void value() const {
    if (!has_value()) {
      detail::ExpectedAccessFailure("value() called on an Expected<void> holding an error");
    }
  }

  // CheckHasError() guarantees the optional is engaged; the analyzer cannot see through it.
  // NOLINTBEGIN(bugprone-unchecked-optional-access)
  [[nodiscard]] E& error() & {
    CheckHasError();
    return *error_;
  }
  [[nodiscard]] const E& error() const& {
    CheckHasError();
    return *error_;
  }
  [[nodiscard]] E&& error() && {
    CheckHasError();
    return std::move(*error_);
  }
  // NOLINTEND(bugprone-unchecked-optional-access)

 private:
  void CheckHasError() const noexcept {
    if (has_value()) {
      detail::ExpectedAccessFailure("error() called on a successful Expected<void>");
    }
  }

  std::optional<E> error_;
};

/// Shorthand for returning a failure: `return MakeError(ErrorCode::kNotFound, "...");`
[[nodiscard]] inline Unexpected<Error> MakeError(ErrorCode code, std::string message,
                                                 std::string context = {}) {
  return Unexpected<Error>(Error{code, std::move(message), std::move(context)});
}

}  // namespace dsb
