#include "workbench_request.h"

#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/core/mode_parser.h"
#include "dsb/describe/json_codec.h"

#include "common_options.h"
#include "page_address.h"

namespace dsb::cli {

void AddWorkbenchRequestOptions(CLI::App& command, std::string& story, std::string& mode,
                                std::string& args, std::string_view default_story) {
  command.add_option("--story", story, std::format("Story to open (default: {})", default_story))
      ->type_name("STORY");
  command.add_option("--mode", mode, "The story's mode, such as 'light,compact,phone'")
      ->type_name("MODE");
  command.add_option("--args", args, "Props for the story of --story: JSON, or @file")
      ->type_name("JSON");
}

Expected<app_ui::WorkbenchOptions> ResolveWorkbenchOptions(const WorkbenchRequest& request,
                                                           const CommandContext& context) {
  if (!request.story.empty()) {
    if (auto story = context.service->GetStory(request.story); !story) {
      return Unexpected(std::move(story).error());
    }
  }
  std::optional<Mode> mode;
  if (!request.mode.empty()) {
    Expected<Mode> parsed = ParseMode(request.mode, context.service->Modes());
    if (!parsed) {
      return Unexpected(std::move(parsed).error());
    }
    mode = std::move(parsed).value();
  }
  Expected<Json> args = ReadArgsOption(request.args, context);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  if (describe::HasOverrides(*args)) {
    if (request.story.empty()) {
      return MakeError(ErrorCode::kInvalidArgument,
                       "--args needs --story: props fit one story, and without --story the "
                       "workbench opens one of its own choosing",
                       "--args");
    }
    // The window could only show a mistake in the props inside it, so they are tried here
    // first, in a session like the one it opens.
    const ModeSpace& space = context.service->Modes();
    if (auto session = context.service->OpenSession({.story = std::string(request.story),
                                                     .mode = mode.value_or(DefaultMode(space)),
                                                     .args = *args});
        !session) {
      return Unexpected(std::move(session).error());
    }
  }
  return app_ui::WorkbenchOptions{
      .program = std::string(context.program),
      .story = std::string(request.story),
      .mode = std::move(mode),
      .args = args->is_null() ? Json::object() : std::move(args).value(),
      .settings_dir = app_ui::Workbench::DefaultSettingsDirectory(context.program),
      .page_address = PageAddress()};
}

}  // namespace dsb::cli
