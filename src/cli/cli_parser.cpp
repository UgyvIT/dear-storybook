#include "cli_parser.h"

#include <format>
#include <optional>
#include <span>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

#include <CLI/CLI.hpp>

#include "dsb/cli/cli.h"
#include "dsb/version.h"

#include "command_set.h"
#include "common_options.h"
#include "gui_launcher.h"

namespace dsb::cli {
namespace {

void AddGlobalOptions(CLI::App& app, GlobalOptions& global) {
  app.add_option("--config", global.config,
                 "Project config (default: the storybook's own, if it was built with one; "
                 "else dearstorybook.json, searched upwards from the working directory)")
      ->type_name("FILE")
      ->check(NonEmptyPath());
  app.add_option("--snapshots", global.snapshots, "Baseline directory, overriding the config")
      ->type_name("DIR")
      ->check(NonEmptyPath());
  app.add_option("--log-level", global.log_level, "Diagnostics on stderr from this level up")
      ->type_name("LEVEL")
      ->check(CLI::IsMember({"trace", "debug", "info", "warn", "error"}, CLI::ignore_case));
}

// The app the arguments are parsed with; options write into `line`.
void BuildApp(CLI::App& app, CommandLine& line, std::string_view program_name) {
  app.name(std::string(program_name));
  app.description("A component workbench for Dear ImGui: browse, render and test stories.");
  app.set_version_flag("--version", std::format("{} {}", program_name, kVersion));
  app.fallthrough();  // global options are accepted after the command too
  // A build with the window opens it when no command is given; a headless build asks for one.
  app.require_subcommand(HasWindow() ? 0 : 1, 1);
  AddGlobalOptions(app, line.global);
  AddListCommand(app, line);
  AddSchemaCommand(app, line);
  AddDocsCommand(app, line);
  AddShotCommand(app, line);
  AddTestCommand(app, line);
  AddMcpCommand(app, line);
  AddGuiCommand(app, line);
  AddScreenshotUiCommand(app, line);
  // Last: CLI11 copies the footer into every command added after it.
  if (HasWindow()) {
    app.footer("Without a command, the workbench window opens (the gui command).");
  }
}

}  // namespace

ParseOutcome ParseCommandLine(std::span<const std::string> args, std::string_view program_name) {
  const std::string program(program_name);
  std::vector<const char*> argv{program.c_str()};
  for (const std::string& arg : args) {
    argv.push_back(arg.c_str());
  }
  CommandLine line;
  CLI::App app;
  BuildApp(app, line, program_name);
  try {
    app.parse(static_cast<int>(argv.size()), argv.data());
  } catch (const CLI::ParseError& error) {
    std::ostringstream out;
    std::ostringstream err;
    const int code = app.exit(error, out, err);
    return {.command_line = std::nullopt,
            .exit_code = code == 0 ? ToInt(ExitCode::kSuccess) : ToInt(ExitCode::kUsage),
            .out = out.str(),
            .err = err.str()};
  }
  if (app.get_subcommands().empty()) {
    line.command = GuiCommand{};
  }
  return {.command_line = std::move(line), .exit_code = 0, .out = {}, .err = {}};
}

}  // namespace dsb::cli
