#pragma once

#include <string>
#include <string_view>

#include "dsb/describe/field.h"

#include "support/found.h"

namespace dsb::testing {

/// The field at the JSON pointer `path` in `tree`. Without one it throws, which fails the test
/// with the path in its message, where dereferencing the null of Find() would crash it.
[[nodiscard]] inline const describe::Field& FieldAt(const describe::FieldTree& tree,
                                                    std::string_view path) {
  return Found(tree.Find(path), "field at " + std::string(path));
}

[[nodiscard]] inline describe::Field& FieldAt(describe::FieldTree& tree, std::string_view path) {
  return Found(tree.Find(path), "field at " + std::string(path));
}

}  // namespace dsb::testing
