// `shot`: renders one story to a PNG file, optionally with its metrics as JSON.

#include <filesystem>
#include <format>
#include <memory>
#include <utility>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/image/png.h"
#include "dsb/services/dto_json.h"

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"

namespace dsb::cli {
namespace {

// Warnings the story logged go to stderr: the image may look right and still be wrong.
void ReportWarnings(const services::RenderResult& result, const CommandContext& context) {
  for (const harness::LogEntry& entry : result.logs) {
    if (entry.level >= LogLevel::kWarn) {
      *context.err << std::format("{}: {} (frame {}, {})\n", LogLevelName(entry.level),
                                  entry.message, entry.frame, harness::LogSourceName(entry.source));
    }
  }
}

}  // namespace

void AddShotCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<ShotCommand>();
  CLI::App* shot = root.add_subcommand("shot", "Render a story to a PNG file");
  shot->add_option("story", command->story, "Story id")->required()->type_name("STORY");
  AddStorySetupOptions(*shot, {.mode = &command->mode,
                               .args = &command->args,
                               .state = &command->state,
                               .viewport = &command->viewport,
                               .background = &command->background});
  shot->add_option("-o,--output", command->output, "PNG file (default: <story>.png)")
      ->type_name("FILE.png")
      ->check(NonEmptyPath());
  shot->add_option("--metrics", command->metrics, "Also write metrics, logs and actions")
      ->type_name("FILE.json")
      ->check(NonEmptyPath());
  shot->final_callback([&line, command] { line.command = *command; });
}

int RunShotCommand(const ShotCommand& command, const CommandContext& context) {
  Expected<Json> args = ReadArgsOption(command.args, context);
  if (!args) {
    return Fail(args.error(), context);
  }
  const Expected<services::RenderResult> result =
      context.service->Render({.story = command.story,
                               .mode = command.mode,
                               .setup = {.args = std::move(args).value(),
                                         .viewport = command.viewport,
                                         .state = command.state,
                                         .background = command.background}});
  if (!result) {
    return Fail(result.error(), context);
  }
  ReportWarnings(*result, context);
  const std::filesystem::path png =
      ResolvePath(command.output.empty() ? result->story + ".png" : command.output, context);
  if (Expected<void> written = WritePngFile(png, result->image); !written) {
    return Fail(written.error(), context);
  }
  if (!command.metrics.empty()) {
    if (Expected<void> written = WriteText(command.metrics, DumpJsonPretty(Json(*result)), context);
        !written) {
      return Fail(written.error(), context);
    }
  }
  if (command.metrics != "-") {  // stdout holds the metrics alone, for a parser
    *context.out << std::format("{} ({}x{}, {})\n", png.string(), result->image.Width(),
                                result->image.Height(), result->mode);
  }
  return 0;
}

}  // namespace dsb::cli
