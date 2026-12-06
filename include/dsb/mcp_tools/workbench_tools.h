#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/base/process.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/supervisor.h"
#include "dsb/services/workbench_service.h"

namespace dsb::mcp_tools {

/// How open_in_gui starts the workbench window.
struct GuiLauncher {
  /// The storybook program, which has the gui command.
  std::filesystem::path executable;
  /// The global options the server was started with ("--config", "ci.json" and the like),
  /// passed on so that the window opens the project the server checked the story against.
  std::vector<std::string> options{};
  /// Starts it detached and returns its process id: SpawnDetached, unless a test watches.
  std::function<Expected<int>(const ProcessSpec&)> spawn = SpawnDetached;
};

/// What the workbench offers an MCP client.
struct WorkbenchToolOptions {
  /// Offer the tools that write files (accepting baselines, saving stories). Without it they
  /// are not listed at all, so a model is never tempted to call them.
  bool allow_write = false;
  /// The storybook's command, e.g. "demo_storybook", for texts that tell the user what to run.
  std::string program = "dearstorybook";
  /// Offer open_in_gui, which shows a story in the workbench window for the user. Set only by
  /// builds that have the window; without it the tool is not listed.
  std::optional<GuiLauncher> gui{};
  /// The server is the worker of `mcp`'s supervisor, which serves reload itself: reload is
  /// listed (its calls never reach the worker) and the texts tell the model to use it.
  bool supervised = false;
};

/// What initialize tells the model about the server: what it is for, where to start, and
/// whether it may write files.
[[nodiscard]] std::string WorkbenchInstructions(const WorkbenchToolOptions& options);

/// Registers the storybook's tools, prompts, resources and skill on `server`. Every tool calls
/// the same WorkbenchService method the CLI and the GUI call, so all three see a story
/// identically; the tools only read arguments, call the service and shape the result. The
/// resources serve the conventions, component docs and args schemas; the prompts start the
/// usual tasks (write, review, describe a visual change), and the skill carries the same
/// workflows and the mode syntax for clients that read skills rather than prompts, such as
/// filesystem clients. `service` must outlive `server`.
///
/// Fails when a tool, a prompt or the skill cannot be registered (a programming error, e.g. a
/// duplicate name).
[[nodiscard]] Expected<void> RegisterWorkbench(mcp::Server& server,
                                               const services::WorkbenchService& service,
                                               const WorkbenchToolOptions& options = {});

/// Registers what `mcp`'s supervisor serves itself rather than its worker: reload, which runs
/// the project's build and on success restarts the worker, and get_logs, which reads this
/// process's log, where every worker's log is relayed, so that it survives their crashes.
/// `service` must outlive `supervisor`.
[[nodiscard]] Expected<void> RegisterSupervisorTools(mcp::Supervisor& supervisor,
                                                     const services::WorkbenchService& service);

}  // namespace dsb::mcp_tools
