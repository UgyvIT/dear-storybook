#include "dsb/describe/docs_table.h"

#include <algorithm>
#include <format>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"
#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/json_codec.h"

#include "field_bounds.h"

namespace dsb::describe {
namespace {

// The bounds as the schema states them, which the Docs panel reads its words from.
std::string RangeText(const Field& field) {
  const detail::FieldBounds bounds = detail::BoundsOf(field);
  std::string text;
  if (bounds.min && bounds.max) {
    text = std::format("range {}–{}", detail::FormatDouble(*bounds.min),
                       detail::FormatDouble(*bounds.max));
  } else if (bounds.min) {
    text = std::format("min {}", detail::FormatDouble(*bounds.min));
  } else if (bounds.max) {
    text = std::format("max {}", detail::FormatDouble(*bounds.max));
  }
  const std::string& unit = field.meta.unit;
  if (!unit.empty()) {
    text += text.empty() ? std::format("unit {}", unit) : " " + unit;
  }
  return text;
}

std::string ConstraintsText(const Field& field) {
  std::vector<std::string> parts;
  if (std::string range = RangeText(field); !range.empty()) {
    parts.push_back(std::move(range));
  }
  if (field.meta.step) {
    parts.push_back("step " + detail::FormatDouble(*field.meta.step));
  }
  if (field.kind == FieldKind::kEnum && field.enum_info != nullptr) {
    parts.push_back("one of: " + Join(field.enum_info->Names(), ", "));
  }
  if (!field.meta.options.empty()) {
    parts.push_back("suggestions: " + Join(field.meta.options, ", "));
  }
  if (field.meta.multiline) {
    parts.emplace_back("multiline");
  }
  if (field.meta.read_only) {
    parts.emplace_back("read-only");
  }
  if (field.meta.hidden) {
    parts.emplace_back("hidden");
  }
  return Join(parts, kDocsSeparator);
}

DocsRow MakeRow(const Field& field, const std::string& path, int depth) {
  DocsRow row;
  row.path = path;
  row.name = std::string(field.DisplayLabel());
  row.type = std::string(field.cpp_type);
  const bool engaged_struct = field.kind == FieldKind::kOptional && !field.children.empty()
                              && field.children.front().kind == FieldKind::kGroup;
  if (engaged_struct) {
    row.default_value = "{…}";  // engaged; the member rows carry the values
  } else if (field.kind != FieldKind::kGroup) {
    row.default_value = utf8::Shorten(DumpJson(FieldToJson(field)), kDocsMaxDefaultCodePoints);
  }
  row.constraints = ConstraintsText(field);
  row.doc = field.meta.doc;
  row.depth = depth;
  return row;
}

// Adds the rows of fields and their members. A struct that holds a list of itself, as a tree
// node does, would be listed without end: inside its own rows, the list gets no member rows.
class RowWriter {
 public:
  explicit RowWriter(std::vector<DocsRow>& rows) noexcept : rows_(&rows) {}

  // `base` is prepended to field paths; it is non-empty inside prototypes, whose paths start
  // at their own root.
  void AddRows(const Field& field, const std::string& base, int depth) {
    rows_->push_back(MakeRow(field, base + field.path, depth));
    switch (field.kind) {
      case FieldKind::kGroup:
        AddMembers(field, base, depth);
        break;
      case FieldKind::kOptional:
        if (!field.children.empty() && field.children.front().kind == FieldKind::kGroup) {
          AddMembers(field.children.front(), base, depth);
        } else if (field.children.empty()) {
          AddElementMembers(field, base + field.path, depth);
        }
        break;
      case FieldKind::kList:
        AddElementMembers(field, base + field.path + "/-", depth);
        break;
      default:
        break;
    }
  }

 private:
  using Prototype = const Field& (*)();

  void AddMembers(const Field& group, const std::string& base, int depth) {
    for (const Field& member : group.children) {
      AddRows(member, base, depth + 1);
    }
  }

  // The members of a container's element struct, with the values a new element gets.
  void AddElementMembers(const Field& container, const std::string& base, int depth) {
    const Field prototype = ElementPrototypeOf(container);
    const Prototype type = container.ops->element_prototype;
    if (prototype.kind != FieldKind::kGroup
        || std::ranges::find(expanding_, type) != expanding_.end()) {
      return;
    }
    expanding_.push_back(type);
    AddMembers(prototype, base, depth);
    expanding_.pop_back();
  }

  std::vector<DocsRow>* rows_;
  std::vector<Prototype> expanding_{};  // the element structs whose rows are being added
};

}  // namespace

std::vector<DocsRow> BuildDocsRows(const FieldTree& defaults) {
  std::vector<DocsRow> rows;
  RowWriter writer(rows);
  for (const Field& field : defaults.fields) {
    writer.AddRows(field, "", 0);
  }
  return rows;
}

}  // namespace dsb::describe
