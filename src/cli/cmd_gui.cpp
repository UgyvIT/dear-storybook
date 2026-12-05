// `gui`: opens the workbench window.

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/core/mode_parser.h"

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"
#include "gui_launcher.h"

namespace dsb::cli {
namespace {

Expected<app_ui::WorkbenchOptions> ResolveOptions(const GuiCommand& command,
                                                  const CommandContext& context) {
  if (!command.story.empty()) {
    if (auto story = context.service->GetStory(command.story); !story) {
      return Unexpected(std::move(story).error());
    }
  }
  std::optional<Mode> mode;
  if (!command.mode.empty()) {
    Expected<Mode> parsed = ParseMode(command.mode, context.service->Modes());
    if (!parsed) {
      return Unexpected(std::move(parsed).error());
    }
    mode = std::move(parsed).value();
  }
  Expected<Json> args = ReadArgsOption(command.args, context);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  return app_ui::WorkbenchOptions{
      .program = std::string(context.program),
      .story = command.story,
      .mode = std::move(mode),
      .args = args->is_null() ? Json::object() : std::move(args).value(),
      .settings_dir = app_ui::Workbench::DefaultSettingsDirectory(context.program)};
}

}  // namespace

void AddGuiCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<GuiCommand>();
  CLI::App* gui = root.add_subcommand("gui", "Open the workbench window");
  gui->add_option("--story", command->story, "Story to open first (default: the first one)")
      ->type_name("STORY");
  gui->add_option("--mode", command->mode, "Mode, such as 'light,compact,phone'")
      ->type_name("MODE");
  gui->add_option("--args", command->args, "Props for the story: JSON, or @file")
      ->type_name("JSON");
  // For smoke tests: close the window by itself after N frames.
  gui->add_option("--quit-after-frames", command->quit_after_frames)->group("");
  gui->final_callback([&line, command] { line.command = *command; });
}

int RunGuiCommand(const GuiCommand& command, const CommandContext& context) {
  Expected<app_ui::WorkbenchOptions> options = ResolveOptions(command, context);
  if (!options) {
    return Fail(options.error(), context);
  }
  const Expected<int> code =
      LaunchWorkbench(*context.service, std::move(options).value(), command.quit_after_frames);
  if (!code) {
    return Fail(code.error(), context);
  }
  return *code;
}

}  // namespace dsb::cli
