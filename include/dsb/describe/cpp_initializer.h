#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "dsb/describe/field.h"

namespace dsb::describe {

/// A designated initializer of a props object, in pieces, so that callers can place it: a
/// call argument (BuildCppSnippet), an assignment in a story's args (saved stories).
struct CppInitializer {
  /// Static arrays the designators name, one per changed span, because a braced list cannot
  /// initialize a std::span: "static const std::string_view kTags[] = {\"new\"};". They must
  /// precede the initializer.
  std::vector<std::string> declarations{};
  /// ".name = value", one per member that differs from the defaults, in declaration order
  /// (designated initializers require it).
  std::vector<std::string> designators{};
};

/// The designators that turn `defaults` into `current`, and the declarations they need.
/// `defaults` must reflect a value-initialized props instance of the same type: those are the
/// values omitted designators take. Nested structs list only the members that differ from the
/// struct's own defaults; optionals and lists, when changed, are written whole.
[[nodiscard]] CppInitializer BuildCppInitializer(const FieldTree& current,
                                                 const FieldTree& defaults);

/// The ASCII letters and digits of `text` as one PascalCase word: each run of them starts
/// with an upper-case letter, everything else separates runs and is dropped.
/// "display-status-badge--long-text" -> "DisplayStatusBadgeLongText", "/columns/0/tags" ->
/// "Columns0Tags". Empty when `text` has no letter or digit. Prefixed with "k" it names the
/// static arrays of CppInitializer.
[[nodiscard]] std::string PascalCaseName(std::string_view text);

}  // namespace dsb::describe
