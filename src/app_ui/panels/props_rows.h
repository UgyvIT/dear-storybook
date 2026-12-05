#pragma once

#include <string>
#include <vector>

#include "dsb/base/json.h"

namespace dsb::app_ui {

/// One row of the Docs panel's props table, read from a JSON Schema of the args (see
/// describe::BuildJsonSchema). It says what describe::DocsRow says, in the same words, but
/// needs nothing but the schema the service hands out.
struct PropRow {
  /// The member as C++ spells it: "maxWidth", "footer.primaryLabel", "columns[].title".
  std::string name{};
  std::string type{};           ///< The C++ type ("std::string_view"); empty when unknown.
  std::string default_value{};  ///< Compact JSON; long values end in an ellipsis.
  std::string constraints{};    ///< "range 0–400 px · step 0.05", "one of: Info, Warning", ...
  std::string doc{};            ///< The member's description.
  int depth = 0;                ///< 0 for the props' own members, 1 for theirs, and so on.

  bool operator==(const PropRow&) const = default;
};

/// The rows of `schema`'s properties, depth-first in declaration order: the members of a
/// nested struct follow it, and those of a list's elements follow the list. Anything that is
/// not an object schema with properties gives no rows.
[[nodiscard]] std::vector<PropRow> BuildPropRows(const Json& schema);

}  // namespace dsb::app_ui
