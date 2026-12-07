#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace dsb::testing {

/// What `found` points to. A null throws std::out_of_range naming `what` ("no " + what), which
/// fails the test with that name where dereferencing it would crash the test program.
template <class T>
[[nodiscard]] T& Found(T* found, std::string_view what) {
  if (found == nullptr) {
    throw std::out_of_range("no " + std::string(what));
  }
  return *found;
}

}  // namespace dsb::testing
