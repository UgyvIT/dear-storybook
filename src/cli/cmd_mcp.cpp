// `mcp`: serves the storybook to an AI agent over MCP on stdin and stdout.

#include <filesystem>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

#include <CLI/CLI.hpp>

#include "dsb/base/log.h"
#include "dsb/base/process.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/transport.h"
#include "dsb/mcp_tools/workbench_tools.h"
#include "dsb/services/log_store.h"
#include "dsb/version.h"

#include "broken_pipe.h"
#include "cli_output.h"
#include "command_set.h"
#include "gui_launcher.h"

namespace dsb::cli {
namespace {

// The process's own stdin and stdout get the default transport, which switches them to binary
// mode where the platform distinguishes it, so that line ends pass unchanged. Other streams
// (tests) are used as they are.
std::unique_ptr<mcp::Transport> OpenTransport(const CommandContext& context) {
  if (context.in == &std::cin && context.out == &std::cout) {
    return std::make_unique<mcp::StdioTransport>();
  }
  return std::make_unique<mcp::StdioTransport>(*context.in, *context.out);
}

mcp::ServerInfo Info(const mcp_tools::WorkbenchToolOptions& options) {
  return {.name = "dearstorybook",
          .title = std::format("{} (DearStorybook)", options.program),
          .version = std::string(kVersion),
          .instructions = mcp_tools::WorkbenchInstructions(options)};
}

// open_in_gui starts this very program with the gui command, where the build has the window.
std::optional<mcp_tools::GuiLauncher> WindowLauncher() {
  if (!HasWindow()) {
    return std::nullopt;
  }
  Expected<std::filesystem::path> self = CurrentExecutable();
  if (!self) {
    LogWarn("mcp", "open_in_gui is not offered: {}", self.error().message);
    return std::nullopt;
  }
  return mcp_tools::GuiLauncher{.executable = std::move(self).value()};
}

}  // namespace

void AddMcpCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<McpCommand>();
  CLI::App* mcp =
      root.add_subcommand("mcp", "Serve the storybook to an AI agent over MCP on stdin/stdout");
  mcp->add_flag("--allow-write", command->allow_write,
                "Offer the tools that write files: accept_baseline and save_story");
  mcp->final_callback([&line, command] { line.command = *command; });
}

int RunMcpCommand(const McpCommand& command, const CommandContext& context) {
  IgnoreBrokenPipe();
  // stdout carries protocol lines only. The log goes to stderr and into a store that get_logs
  // reads, because clients usually hide the server's stderr.
  auto logs = std::make_shared<services::LogStore>(services::LogStore::kDefaultCapacity,
                                                   std::make_shared<StreamLogSink>(*context.err));
  const ScopedLogSink logging(logs);
  context.service->UseLogStore(logs);

  const mcp_tools::WorkbenchToolOptions options{.allow_write = command.allow_write,
                                                .program = std::string(context.program),
                                                .gui = WindowLauncher()};
  mcp::Server server(Info(options));
  if (Expected<void> registered = mcp_tools::RegisterWorkbench(server, *context.service, options);
      !registered) {
    return Fail(registered.error(), context);
  }
  const std::unique_ptr<mcp::Transport> transport = OpenTransport(context);
  if (Expected<void> served = server.Run(*transport); !served) {
    return Fail(served.error(), context);
  }
  return 0;
}

}  // namespace dsb::cli
