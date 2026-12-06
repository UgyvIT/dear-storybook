#include "dsb/describe/cpp_initializer.h"

#include <cctype>
#include <cstddef>
#include <format>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/describe/json_codec.h"

#include "cpp_literal.h"

namespace dsb::describe {
namespace {

// "/columns/0/tags" -> "kColumns0Tags": a name for the static array behind a span.
std::string ArrayName(std::string_view path) {
  const std::string name = PascalCaseName(path);
  return name.empty() ? "kValues" : "k" + name;
}

/// Builds initializer text for fields, collecting the declarations spans need.
class InitializerWriter {
 public:
  // ".name = value" for each member of `current` that differs from `reference`.
  std::vector<std::string> Designators(std::span<const Field> current,
                                       std::span<const Field> reference) {
    std::vector<std::string> designators;
    for (std::size_t i = 0; i < current.size() && i < reference.size(); ++i) {
      if (!SameFieldValue(current[i], reference[i])) {
        designators.push_back(std::format(".{} = {}", current[i].name, Value(current[i])));
      }
    }
    return designators;
  }

  [[nodiscard]] std::vector<std::string> TakeDeclarations() { return std::move(declarations_); }

 private:
  // ArrayName(path), numbered when another array of this initializer has it already:
  // "/footerTags" and "/footer/tags" both give kFooterTags, "/grid/1/11" and "/grid/11/1"
  // both kGrid111.
  std::string UniqueArrayName(std::string_view path) {
    const std::string base = ArrayName(path);
    std::string name = base;
    for (int number = 2; !array_names_.insert(name).second; ++number) {
      name = std::format("{}{}", base, number);
    }
    return name;
  }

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
    // A braced list cannot initialize an optional (and {} leaves it empty): name the value's
    // type, as for a group, a colour, a vector or a list.
    std::string text = Value(value);
    return text.starts_with('{') ? std::string(value.cpp_type) + text : text;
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
    // std::span has no initializer-list constructor before C++26: point it at an array of the
    // span's element type, as its type name spells it ("const Column", "const char* const").
    constexpr std::string_view kSpan = "std::span<";
    const std::string_view element =
        list.cpp_type.substr(kSpan.size(), list.cpp_type.size() - kSpan.size() - 1);
    const std::string name = UniqueArrayName(list.path);
    declarations_.push_back(std::format("static {} {}[] = {};", element, name, braced));
    return name;
  }

  std::vector<std::string> declarations_;
  std::set<std::string> array_names_;
};

}  // namespace

CppInitializer BuildCppInitializer(const FieldTree& current, const FieldTree& defaults) {
  InitializerWriter writer;
  CppInitializer initializer;
  initializer.designators = writer.Designators(current.fields, defaults.fields);
  initializer.declarations = writer.TakeDeclarations();
  return initializer;
}

std::string PascalCaseName(std::string_view text) {
  std::string name;
  bool start_of_word = true;
  for (const char c : text) {
    if (std::isalnum(static_cast<unsigned char>(c)) == 0) {
      start_of_word = true;
      continue;
    }
    name += start_of_word ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : c;
    start_of_word = false;
  }
  return name;
}

}  // namespace dsb::describe
