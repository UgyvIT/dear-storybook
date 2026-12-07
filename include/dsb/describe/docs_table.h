#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/describe/field.h"

namespace dsb::describe {

/// The most code points of a default value in a props table; longer ones are shortened.
inline constexpr std::size_t kDocsMaxDefaultCodePoints = 48;
/// What separates the constraints of a row: "range 0–400 px · step 10".
inline constexpr std::string_view kDocsSeparator = " · ";

/// One row of a component's props table (Docs tab, Markdown docs, MCP get_component).
struct DocsRow {
  std::string path{};           ///< JSON pointer; "/-/" stands for "every element" of a list.
  std::string name{};           ///< Member name, or label() where one was given.
  std::string type{};           ///< C++ type: "float", "std::span<const Column>".
  std::string default_value{};  ///< Compact JSON as typed in args; long values are shortened.
  std::string constraints{};    ///< "range 0–400 px · step 10", "one of: Info, Warning", ...
  std::string doc{};            ///< The doc() text.
  int depth = 0;                ///< Nesting level for indentation: struct members are deeper.
};

/// The rows for a tree reflected from the default instance, depth-first in declaration order.
/// Members of nested structs follow their struct. An engaged optional struct is followed by its
/// members with their values; an empty one, and a list of structs, by the element's members
/// with the values a newly added element gets. Inside those, a list of the same struct, as in a
/// tree node, gets no member rows.
[[nodiscard]] std::vector<DocsRow> BuildDocsRows(const FieldTree& defaults);

}  // namespace dsb::describe
