#include "dsb/describe/docs_table.h"

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"
#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/json_codec.h"

namespace dsb::describe {
namespace {

constexpr std::size_t kMaxDefaultCodePoints = 48;
constexpr std::string_view kSeparator = " · ";

// Shortens text to `max` code points, the last of them an ellipsis.
std::string Shorten(std::string_view text, std::size_t max) {
  if (utf8::CountCodePoints(text) <= max) {
    return std::string(text);
  }
  std::size_t offset = 0;
  for (std::size_t i = 0; i + 1 < max; ++i) {
    offset += utf8::DecodeOne(text.substr(offset)).length;
  }
  return std::string(text.substr(0, offset)) + "…";
}

std::string RangeText(const FieldMeta& meta) {
  std::string text;
  if (meta.min && meta.max) {
    text = std::format("range {}–{}", detail::FormatDouble(*meta.min),
                       detail::FormatDouble(*meta.max));
  } else if (meta.min) {
    text = std::format("min {}", detail::FormatDouble(*meta.min));
  } else if (meta.max) {
    text = std::format("max {}", detail::FormatDouble(*meta.max));
  }
  if (!meta.unit.empty()) {
    text += text.empty() ? std::format("unit {}", meta.unit) : " " + meta.unit;
  }
  return text;
}

std::string ConstraintsText(const Field& field) {
  std::vector<std::string> parts;
  if (std::string range = RangeText(field.meta); !range.empty()) {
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
  return Join(parts, kSeparator);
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
    row.default_value = Shorten(DumpJson(FieldToJson(field)), kMaxDefaultCodePoints);
  }
  row.constraints = ConstraintsText(field);
  row.doc = field.meta.doc;
  row.depth = depth;
  return row;
}

// `base` is prepended to field paths; it is non-empty inside prototypes, whose paths start
// at their own root.
void AddRows(std::vector<DocsRow>& rows, const Field& field, const std::string& base, int depth) {
  rows.push_back(MakeRow(field, base + field.path, depth));
  const auto add_members = [&](const Field& group, const std::string& group_base) {
    for (const Field& member : group.children) {
      AddRows(rows, member, group_base, depth + 1);
    }
  };
  switch (field.kind) {
    case FieldKind::kGroup:
      add_members(field, base);
      break;
    case FieldKind::kOptional:
      if (!field.children.empty() && field.children.front().kind == FieldKind::kGroup) {
        add_members(field.children.front(), base);
      } else if (field.children.empty()) {
        const Field prototype = ElementPrototypeOf(field);
        if (prototype.kind == FieldKind::kGroup) {
          add_members(prototype, base + field.path);
        }
      }
      break;
    case FieldKind::kList: {
      const Field prototype = ElementPrototypeOf(field);
      if (prototype.kind == FieldKind::kGroup) {
        add_members(prototype, base + field.path + "/-");
      }
      break;
    }
    default:
      break;
  }
}

}  // namespace

std::vector<DocsRow> BuildDocsRows(const FieldTree& defaults) {
  std::vector<DocsRow> rows;
  for (const Field& field : defaults.fields) {
    AddRows(rows, field, "", 0);
  }
  return rows;
}

}  // namespace dsb::describe
