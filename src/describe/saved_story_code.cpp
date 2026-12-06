#include "dsb/describe/saved_story_code.h"

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/describe/cpp_initializer.h"

#include "cpp_literal.h"
#include "cpp_scope.h"

namespace dsb::describe {
namespace {

// The layout of the block: the project's column limit, the column of the story's members
// (under ".name") and of the args lambda's body, and of designators that wrap.
constexpr std::size_t kColumnLimit = 100;
constexpr std::string_view kStoryIndent = "                 ";
constexpr std::string_view kBodyIndent = "                   ";
constexpr std::string_view kWrappedIndent = "                       ";

// "props = {...};", one designator per line when the single line would be too long.
std::string Assignment(const CppInitializer& initializer) {
  std::string line = "props = {" + Join(initializer.designators, ", ") + "};";
  if (kBodyIndent.size() + line.size() <= kColumnLimit) {
    return std::string(kBodyIndent) + line + "\n";
  }
  std::string block = std::string(kBodyIndent) + "props = {\n";
  for (const std::string& designator : initializer.designators) {
    block += std::string(kWrappedIndent) + designator + ",\n";
  }
  return block + std::string(kBodyIndent) + "};\n";
}

// The `.stories` member: one story, with an args lambda when anything differs from Props{}.
std::string StoriesMember(std::string_view name, std::string_view props_type,
                          const CppInitializer& initializer) {
  const std::string story = "    .stories = {{.name = " + detail::CppStringLiteral(name);
  if (initializer.designators.empty()) {
    return story + "}},\n";
  }
  std::string member = story + ",\n";
  member += std::format("{}.args = []({}& props) {{\n", kStoryIndent, props_type);
  for (const std::string& declaration : initializer.declarations) {
    member += std::string(kBodyIndent) + declaration + "\n";
  }
  member += Assignment(initializer);
  return member + std::string(kStoryIndent) + "}}},\n";
}

}  // namespace

std::string SavedStoryMarker(std::string_view story_id) {
  return std::format("// dsb:saved-story {}", story_id);
}

std::string SavedStoryVariable(std::string_view story_id) {
  return "kSaved" + PascalCaseName(story_id);
}

Expected<std::string> BuildSavedStoryCode(const SavedStory& story, const FieldTree& args,
                                          const FieldTree& defaults) {
  Expected<detail::CppScope> scope = detail::SplitQualifiedName(story.props_type);
  if (!scope) {
    return Unexpected(std::move(scope).error());
  }
  const std::string id = MakeStoryId(story.component, story.name);
  std::string code = SavedStoryMarker(id) + "\n";
  code += detail::OpenNamespaces(scope->namespaces);
  code += std::format("static const dsb::ExtraStories<{}> {}{{\n", scope->type_name,
                      SavedStoryVariable(id));
  code += std::format("    .component = {},\n", detail::CppStringLiteral(story.component));
  code += std::format("    .from = {},\n", detail::CppStringLiteral(story.from));
  code += StoriesMember(story.name, scope->type_name, BuildCppInitializer(args, defaults));
  code += "};\n";
  return code + detail::CloseNamespaces(scope->namespaces);
}

}  // namespace dsb::describe
