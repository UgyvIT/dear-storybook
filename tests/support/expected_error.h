#pragma once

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

}  // namespace dsb::testing
