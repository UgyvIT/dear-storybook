#pragma once

#include <optional>
#include <string>
#include <vector>

namespace dsb::describe {

/// Metadata attached to a field by the Describe chain (.doc(), .range(), .unit(), ...).
/// It drives the controls, the documentation table, the JSON Schema and validation.
struct FieldMeta {
  std::string doc{};    ///< One sentence on what the field means and when to change it.
  std::string unit{};   ///< Display unit such as "px" or "%".
  std::string label{};  ///< Display label; the field name is used when empty.
  std::optional<double> min{};
  std::optional<double> max{};
  std::optional<double> step{};
  bool multiline = false;              ///< Text fields: edit in a multi-line box.
  bool hidden = false;                 ///< Not shown in the Controls panel (still serialized).
  bool read_only = false;              ///< Shown but not editable.
  std::vector<std::string> options{};  ///< Suggested values for text fields.

  bool operator==(const FieldMeta&) const = default;
};

}  // namespace dsb::describe
