#include "dsb/cli/cli.h"

#include <format>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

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
// Conflicting stories, or a second host adapter: which one wins depends on the order of static
// initialization, so no command runs on them.
bool ReportRegistrationErrors(const Registry& registry, const HostAdapterSlot& adapters,
                              std::ostream& err) {
  const std::vector<std::string> extra_adapters = adapters.Conflicts();
  if (registry.RegistrationErrors().empty() && extra_adapters.empty()) {
    return false;
  }
  for (const Error& error : registry.RegistrationErrors()) {
    err << "error: " << error.message << '\n';
  }
  for (const std::string& adapter : extra_adapters) {
    err << std::format(
        "error: The host adapter '{}' was registered besides '{}'; register one per storybook\n",
        adapter, adapters.Name());
  }
  err << "The storybook's registrations conflict; fix the registrations above.\n";
  return true;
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

// The exit code of the command, or a runtime error when its results could not be written: a
// full disk or a closed pipe must not pass for success.
int CheckResultsWritten(int code, std::ostream& out, std::ostream& err) {
  out.flush();
  if (out) {
    return code;
  }
  err << "error: Could not write the results to standard output\n";
  return code == 0 ? ToInt(ExitCode::kRuntimeError) : code;
}

int Run(std::span<const std::string> args, const Registry& registry, const StorybookInfo& info,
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
  if (ReportRegistrationErrors(registry, *environment.adapters, err)) {
    return ToInt(ExitCode::kRegistrationError);
  }
  const std::filesystem::path working_dir = WorkingDirectory(environment);
  Expected<services::ProjectConfig> config = LoadConfig(line.global, info, working_dir);
  CommandContext context{.in = environment.in,
                         .out = &out,
                         .err = &err,
                         .working_dir = working_dir,
                         .colour = environment.colour,
                         .program = info.name,
                         .global = line.global};
  if (!config) {
    return Fail(config.error(), context);
  }
  context.service = std::make_shared<services::WorkbenchService>(
      registry, environment.adapters->Create(), std::move(config).value());
  return Dispatch(line.command, context);
}

}  // namespace

int RunCli(std::span<const std::string> args, const Registry& registry, const StorybookInfo& info,
           const CliEnvironment& environment) {
  return CheckResultsWritten(Run(args, registry, info, environment), *environment.out,
                             *environment.err);
}

}  // namespace dsb::cli
