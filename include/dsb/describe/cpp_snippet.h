#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "dsb/describe/field.h"

namespace dsb::describe {

struct SnippetOptions {
  /// The component function; empty derives it from the props type (see DefaultFunctionName).
  std::string function{};
  /// The ImGui id passed first; empty for components that take no id.
  std::string id = "##id";
  /// The call is broken into one designator per line when a single line would be longer.
  std::size_t wrap_column = 100;
};

/// "demo::ui::StatusBadgeProps" -> "StatusBadge": the unqualified name without a trailing
/// "Props".
[[nodiscard]] std::string DefaultFunctionName(std::string_view props_type_name);

/// The C++ call that draws the component with the current args, ready to paste:
///
///     StatusBadge("##id", {.text = "Waiting for truck", .tone = Tone::Warning});
///
/// Only members that differ from `defaults` appear, in declaration order (designated
/// initializers require it). `defaults` must reflect a value-initialized props instance:
/// those are the values omitted designators take. Nested structs list only the members that
/// differ from the struct's own defaults; spans, which a braced list cannot initialize, get a
/// static array declared before the call. The result ends with a newline.
[[nodiscard]] std::string BuildCppSnippet(const FieldTree& current, const FieldTree& defaults,
                                          const SnippetOptions& options = {});

}  // namespace dsb::describe
