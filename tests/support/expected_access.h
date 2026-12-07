#pragma once

#include <stdexcept>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/base/expected.h"

namespace dsb::testing {

/// The error of `result`, which must have failed. A value fails the test and gives an empty
/// Error, where Expected::error() would end the whole test program.
template <class T>
[[nodiscard]] Error ErrorOf(const Expected<T>& result) {
  if (result) {
    ADD_FAILURE() << "expected an error, got a value";
    return {};
  }
  return result.error();
}

/// The value of `result`, which must have succeeded. An error throws std::runtime_error with its
/// text, which fails the test with it, where Expected::value() would end the whole test program
/// without a word of the error. It throws, not returns a default, so that the test reads nothing
/// past an empty value (the pixels of an empty image, say).
template <class T>
[[nodiscard]] T ValueOf(Expected<T> result) {
  if (!result) {
    throw std::runtime_error("expected a value, got: " + result.error().ToString());
  }
  return std::move(result).value();
}

}  // namespace dsb::testing
