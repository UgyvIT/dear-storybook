// `list`: the stories or components of the storybook, as a table or as JSON.

#include <cstddef>
#include <format>
#include <memory>
#include <string>
#include <string_view>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/services/dto_json.h"

#include "command_set.h"
#include "text_table.h"

namespace dsb::cli {
namespace {

// "1 story", "4 stories".
std::string Count(std::size_t count, std::string_view one, std::string_view many) {
  return std::format("{} {}", count, count == 1 ? one : many);
}

std::string ComponentTable(const services::ListComponentsResult& result) {
  TextTable table({"ID", "TITLE", "STORIES"});
  for (const services::ComponentSummary& component : result.components) {
    table.AddRow({component.id, component.title, std::to_string(component.story_count)});
  }
  return table.Render() + Count(table.RowCount(), "component", "components") + '\n';
}

std::string StoryTable(const services::ListStoriesResult& result, const Registry& registry) {
  TextTable table({"ID", "TITLE", "PLAY"});
  for (const services::StorySummary& story : result.stories) {
    const StoryEntry* entry = registry.FindStory(story.id);
    table.AddRow(
        {story.id, entry != nullptr ? entry->Path() : story.name, story.has_play ? "yes" : ""});
  }
  return table.Render() + Count(table.RowCount(), "story", "stories") + '\n';
}

}  // namespace

void AddListCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<ListCommand>();
  CLI::App* list = root.add_subcommand("list", "List the stories, or the components");
  list->add_option("--filter", command->filter,
                   "Comma-separated globs on ids and titles, e.g. 'Display/*'")
      ->type_name("GLOB");
  list->add_flag("--components", command->components, "List components instead of stories");
  list->add_flag("--json", command->json, "Print JSON for scripts and agents");
  list->final_callback([&line, command] { line.command = *command; });
}

int RunListCommand(const ListCommand& command, const CommandContext& context) {
  const services::ListFilter filter{.pattern = command.filter};
  const services::WorkbenchService& service = *context.service;
  if (command.components) {
    const services::ListComponentsResult result = service.ListComponents(filter);
    *context.out << (command.json ? DumpJsonPretty(Json(result)) : ComponentTable(result));
  } else {
    const services::ListStoriesResult result = service.ListStories(filter);
    *context.out << (command.json ? DumpJsonPretty(Json(result))
                                  : StoryTable(result, service.Stories()));
  }
  return 0;
}

}  // namespace dsb::cli
