#include "dsb/cli/cli.h"

#include <memory>
#include <system_error>
#include <utility>
#include <variant>

#include "dsb/base/log.h"
#include "dsb/core/host_adapter.h"
#include "dsb/services/project_config.h"
#include "dsb/services/workbench_service.h"

#include "cli_output.h"
#include "cli_parser.h"
#include "command_set.h"

namespace dsb::cli {
namespace {

std::filesystem::path WorkingDirectory(const CliEnvironment& environment) {
  if (!environment.working_dir.empty()) {
    return std::filesystem::absolute(environment.working_dir).lexically_normal();
  }
  std::error_code error;
  std::filesystem::path current = std::filesystem::current_path(error);
  return error ? std::filesystem::path(".") : current;
}

// A storybook whose registrations conflict would answer differently depending on which entry
// won, so no command runs on it.
int ReportRegistrationErrors(const Registry& registry, std::ostream& err) {
  for (const Error& error : registry.RegistrationErrors()) {
    err << "error: " << error.message << '\n';
  }
  err << "The storybook's registrations conflict; fix the stories above.\n";
  return ToInt(ExitCode::kRegistrationError);
}

Expected<services::ProjectConfig> LoadConfig(const GlobalOptions& global, const StorybookInfo& info,
                                             const std::filesystem::path& working_dir) {
  const auto resolve = [&](const std::string& path) {
    return path.empty() ? std::filesystem::path() : (working_dir / path).lexically_normal();
  };
  Expected<services::ProjectConfig> config =
      services::LoadProjectConfig({.explicit_path = resolve(global.config),
                                   .baked_default = info.default_config,
                                   .start_dir = working_dir,
                                   .default_snapshot_dir = info.default_snapshot_dir});
  if (config && !global.snapshots.empty()) {
    config->snapshot_dir = resolve(global.snapshots);
  }
  return config;
}

// One overload per command, so adding a command without running it does not compile.
struct CommandRunner {
  const CommandContext* context;

  int operator()(const ListCommand& command) const { return RunListCommand(command, *context); }
  int operator()(const SchemaCommand& command) const { return RunSchemaCommand(command, *context); }
  int operator()(const DocsCommand& command) const { return RunDocsCommand(command, *context); }
  int operator()(const ShotCommand& command) const { return RunShotCommand(command, *context); }
  int operator()(const TestCommand& command) const { return RunTestCommand(command, *context); }
  int operator()(const McpCommand& command) const { return RunMcpCommand(command, *context); }
  int operator()(const GuiCommand& command) const { return RunGuiCommand(command, *context); }
  int operator()(const ScreenshotUiCommand& command) const {
    return RunScreenshotUiCommand(command, *context);
  }
};

int Dispatch(const Command& command, const CommandContext& context) {
  return std::visit(CommandRunner{.context = &context}, command);
}

}  // namespace

int RunCli(std::span<const std::string> args, const Registry& registry, const StorybookInfo& info,
           const CliEnvironment& environment) {
  std::ostream& out = *environment.out;
  std::ostream& err = *environment.err;
  const ParseOutcome parsed = ParseCommandLine(args, info.name);
  out << parsed.out;
  err << parsed.err;
  if (!parsed.command_line) {
    return parsed.exit_code;
  }
  const CommandLine& line = *parsed.command_line;
  if (const auto level = ParseLogLevel(line.global.log_level)) {
    Logger::Global().SetLevel(*level);
  }
  if (!registry.RegistrationErrors().empty()) {
    return ReportRegistrationErrors(registry, err);
  }
  const std::filesystem::path working_dir = WorkingDirectory(environment);
  Expected<services::ProjectConfig> config = LoadConfig(line.global, info, working_dir);
  CommandContext context{.service = nullptr,  // once the config has loaded
                         .in = environment.in,
                         .out = &out,
                         .err = &err,
                         .working_dir = working_dir,
                         .colour = environment.colour,
                         .program = info.name,
                         .global = line.global};
  if (!config) {
    return Fail(config.error(), context);
  }
  context.service = std::make_shared<services::WorkbenchService>(registry, CreateHostAdapter(),
                                                                 std::move(config).value());
  return Dispatch(line.command, context);
}

}  // namespace dsb::cli
