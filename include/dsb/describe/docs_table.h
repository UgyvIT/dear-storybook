#pragma once

#include <string>
#include <vector>

#include "dsb/describe/field.h"

namespace dsb::describe {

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
/// Members of nested structs follow their struct. Lists and optionals of structs are followed
/// by the element's members with the values a newly added element gets.
[[nodiscard]] std::vector<DocsRow> BuildDocsRows(const FieldTree& defaults);

}  // namespace dsb::describe
