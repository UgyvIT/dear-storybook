#include "dsb/describe/cpp_snippet.h"

#include <cctype>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/type_name.h"
#include "dsb/describe/json_codec.h"

#include "cpp_literal.h"

namespace dsb::describe {
namespace {

constexpr std::string_view kIndent = "    ";

// "/columns/0/tags" -> "kColumns0Tags": a name for the static array behind a span.
std::string ArrayName(std::string_view path) {
  std::string name = "k";
  bool start_of_word = true;
  for (const char c : path) {
    if (std::isalnum(static_cast<unsigned char>(c)) == 0) {
      start_of_word = true;
      continue;
    }
    name += start_of_word ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : c;
    start_of_word = false;
  }
  return name == "k" ? "kValues" : name;
}

/// Builds initializer text for fields, collecting the declarations spans need.
class SnippetWriter {
 public:
  // ".name = value" for each member of `current` that differs from `reference`.
  std::vector<std::string> Designators(std::span<const Field> current,
                                       std::span<const Field> reference) {
    std::vector<std::string> designators;
    for (std::size_t i = 0; i < current.size() && i < reference.size(); ++i) {
      if (FieldToJson(current[i]) != FieldToJson(reference[i])) {
        designators.push_back(std::format(".{} = {}", current[i].name, Value(current[i])));
      }
    }
    return designators;
  }

  [[nodiscard]] const std::vector<std::string>& Declarations() const { return declarations_; }

 private:
  std::string Value(const Field& field) {
    switch (field.kind) {
      case FieldKind::kGroup:
        return GroupValue(field);
      case FieldKind::kOptional:
        return OptionalValue(field);
      case FieldKind::kList:
        return ListValue(field);
      default:
        return detail::CppScalarLiteral(field);
    }
  }

  // Omitted members take the struct's own defaults, so compare against its prototype.
  std::string GroupValue(const Field& group) {
    const Field& prototype = group.ops->type_prototype();
    return "{" + Join(Designators(group.children, prototype.children), ", ") + "}";
  }

  std::string OptionalValue(const Field& optional) {
    if (optional.children.empty()) {
      return "std::nullopt";
    }
    const Field& value = optional.children.front();
    // A designated list cannot deduce the optional's value type, so name it.
    return value.kind == FieldKind::kGroup ? std::string(value.cpp_type) + GroupValue(value)
                                           : Value(value);
  }

  std::string ListValue(const Field& list) {
    std::vector<std::string> elements;
    elements.reserve(list.children.size());
    for (const Field& element : list.children) {
      elements.push_back(Value(element));
    }
    std::string braced = "{" + Join(elements, ", ") + "}";
    if (!list.cpp_type.starts_with("std::span<") || elements.empty()) {
      return braced;
    }
    // std::span has no initializer-list constructor before C++26: point it at an array.
    const bool const_elements = list.cpp_type.starts_with("std::span<const ");
    const std::string name = ArrayName(list.path);
    declarations_.push_back(std::format("static {}{} {}[] = {};", const_elements ? "const " : "",
                                        ElementPrototypeOf(list).cpp_type, name, braced));
    return name;
  }

  std::vector<std::string> declarations_;
};

std::string Call(const std::string& prefix, const std::vector<std::string>& designators,
                 std::size_t wrap_column) {
  if (designators.empty()) {
    return prefix + "{});";
  }
  std::string line = prefix + "{" + Join(designators, ", ") + "});";
  if (line.size() <= wrap_column) {
    return line;
  }
  std::string block = prefix + "{\n";
  for (const std::string& designator : designators) {
    block += std::string(kIndent) + designator + ",\n";
  }
  return block + "});";
}

}  // namespace

std::string DefaultFunctionName(std::string_view props_type_name) {
  std::string_view name = UnqualifiedName(props_type_name);
  constexpr std::string_view kSuffix = "Props";
  if (name.size() > kSuffix.size() && name.ends_with(kSuffix)) {
    name.remove_suffix(kSuffix.size());
  }
  return std::string(name);
}

std::string BuildCppSnippet(const FieldTree& current, const FieldTree& defaults,
                            const SnippetOptions& options) {
  SnippetWriter writer;
  const std::vector<std::string> designators = writer.Designators(current.fields, defaults.fields);
  const std::string function =
      options.function.empty() ? DefaultFunctionName(current.type_name) : options.function;
  const std::string prefix =
      function + "(" + (options.id.empty() ? "" : detail::CppStringLiteral(options.id) + ", ");

  std::string snippet;
  for (const std::string& declaration : writer.Declarations()) {
    snippet += declaration + "\n";
  }
  return snippet + Call(prefix, designators, options.wrap_column) + "\n";
}

}  // namespace dsb::describe
