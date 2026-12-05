#include "dsb/services/docs_markdown.h"

#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/describe/cpp_snippet.h"
#include "dsb/describe/docs_table.h"

#include "markdown.h"
#include "story_args.h"
#include "story_facts.h"

namespace dsb::services {
namespace {

// "/columns/-/title" -> "columns[].title": how the member is spelt in C++.
std::string MemberPath(std::string_view pointer) {
  std::string path;
  for (const std::string_view token : Split(pointer.substr(1), '/')) {
    if (token == "-") {
      path += "[]";
      continue;
    }
    if (!path.empty()) {
      path += '.';
    }
    path += ReplaceAll(ReplaceAll(token, "~1", "/"), "~0", "~");
  }
  return path;
}

std::string Header(const ComponentEntry& component) {
  std::string header =
      std::format("# {}\n\n", component.name.empty() ? component.title : component.name);
  header += std::format("{} · id {} · props {} · drawn by {}\n", markdown::Code(component.title),
                        markdown::Code(component.id), markdown::Code(component.props_type),
                        markdown::Code(component.function + "(id, props)"));
  if (!component.doc.empty()) {
    header += '\n' + component.doc;
    header += component.doc.ends_with('\n') ? "" : "\n";
  }
  return header;
}

std::string PropsTable(const describe::FieldTree& defaults) {
  const std::vector<describe::DocsRow> rows = describe::BuildDocsRows(defaults);
  if (rows.empty()) {
    return "\n## Props\n\nThe component takes no props.\n";
  }
  std::string table =
      "\n## Props\n\n| Prop | Type | Default | Constraints | Description |\n"
      "| --- | --- | --- | --- | --- |\n";
  for (const describe::DocsRow& row : rows) {
    table += std::format(
        "| {} | {} | {} | {} | {} |\n", markdown::Cell(markdown::Code(MemberPath(row.path))),
        markdown::Cell(markdown::Code(row.type)), markdown::Cell(markdown::Code(row.default_value)),
        markdown::Cell(row.constraints), markdown::Cell(row.doc));
  }
  return table;
}

Expected<std::string> StorySection(const StoryEntry& story, const ComponentEntry& component) {
  Expected<std::unique_ptr<ArgsInstance>> args = MakeStoryArgs(story);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  std::string section = std::format("\n### {}\n\n{}", story.name, markdown::Code(story.id));
  for (const std::string& fact : StoryFacts(story)) {
    section += " · " + fact;
  }
  section += '\n';
  if (!story.doc.empty()) {
    section += '\n' + story.doc + (story.doc.ends_with('\n') ? "" : "\n");
  }
  const std::string snippet = describe::BuildCppSnippet(
      (*args)->ReflectInitial(), (*args)->ReflectDefaults(), {.function = component.function});
  return section + '\n' + markdown::CodeBlock("cpp", snippet);
}

}  // namespace

Expected<std::string> ComponentDocsMarkdown(const ComponentEntry& component) {
  Expected<std::unique_ptr<ArgsInstance>> args = MakeComponentArgs(component);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  std::string docs = Header(component) + PropsTable((*args)->ReflectDefaults()) + "\n## Stories\n";
  for (const StoryEntry& story : component.stories) {
    Expected<std::string> section = StorySection(story, component);
    if (!section) {
      return Unexpected(std::move(section).error());
    }
    docs += *section;
  }
  return docs;
}

}  // namespace dsb::services
