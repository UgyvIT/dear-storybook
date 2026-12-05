#include "dsb/describe/cpp_snippet.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/type_name.h"
#include "dsb/describe/cpp_initializer.h"

#include "cpp_literal.h"

namespace dsb::describe {
namespace {

constexpr std::string_view kIndent = "    ";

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
  const CppInitializer initializer = BuildCppInitializer(current, defaults);
  const std::string function =
      options.function.empty() ? DefaultFunctionName(current.type_name) : options.function;
  const std::string prefix =
      function + "(" + (options.id.empty() ? "" : detail::CppStringLiteral(options.id) + ", ");

  std::string snippet;
  for (const std::string& declaration : initializer.declarations) {
    snippet += declaration + "\n";
  }
  return snippet + Call(prefix, initializer.designators, options.wrap_column) + "\n";
}

}  // namespace dsb::describe
