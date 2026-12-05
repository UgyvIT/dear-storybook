#pragma once

// The commands: each adds its options to the parser and runs from its parsed struct.

#include "command_context.h"
#include "commands.h"

namespace CLI {  // NOLINT(readability-identifier-naming): CLI11's namespace
class App;
}  // namespace CLI

namespace dsb::cli {

void AddListCommand(CLI::App& root, CommandLine& line);
void AddSchemaCommand(CLI::App& root, CommandLine& line);
void AddDocsCommand(CLI::App& root, CommandLine& line);
void AddShotCommand(CLI::App& root, CommandLine& line);
void AddTestCommand(CLI::App& root, CommandLine& line);
void AddMcpCommand(CLI::App& root, CommandLine& line);
void AddGuiCommand(CLI::App& root, CommandLine& line);
void AddScreenshotUiCommand(CLI::App& root, CommandLine& line);

[[nodiscard]] int RunListCommand(const ListCommand& command, const CommandContext& context);
[[nodiscard]] int RunSchemaCommand(const SchemaCommand& command, const CommandContext& context);
[[nodiscard]] int RunDocsCommand(const DocsCommand& command, const CommandContext& context);
[[nodiscard]] int RunShotCommand(const ShotCommand& command, const CommandContext& context);
[[nodiscard]] int RunTestCommand(const TestCommand& command, const CommandContext& context);
[[nodiscard]] int RunMcpCommand(const McpCommand& command, const CommandContext& context);
[[nodiscard]] int RunGuiCommand(const GuiCommand& command, const CommandContext& context);
[[nodiscard]] int RunScreenshotUiCommand(const ScreenshotUiCommand& command,
                                         const CommandContext& context);

}  // namespace dsb::cli
