// What initialize tells the model about the server.

#include <format>
#include <string>
#include <string_view>

#include "dsb/mcp_tools/workbench_tools.h"

namespace dsb::mcp_tools {
namespace {

std::string WritingAdvice(const WorkbenchToolOptions& options) {
  if (options.allow_write) {
    return "Writing is allowed: accept_baseline records an inspected change as the new "
           "baseline, and save_story keeps changed args as a new story. Ask the user before "
           "either.";
  }
  return std::format(
      "This server writes no project files; the user accepts baselines with `{} test "
      "--update-baselines`.",
      options.program);
}

// The window, where the build has one.
std::string_view GuiAdvice(const WorkbenchToolOptions& options) {
  return options.gui ? " To show the user a story, open_in_gui opens it in the workbench window."
                     : "";
}

// Rebuilding, where the supervisor serves reload.
std::string_view ReloadAdvice(const WorkbenchToolOptions& options) {
  return options.supervised ? " After changing C++ source, reload rebuilds the storybook and "
                              "restarts this server, or lists the compiler's diagnostics."
                            : "";
}

}  // namespace

std::string WorkbenchInstructions(const WorkbenchToolOptions& options) {
  return std::format(
      "This server is the visual workbench of the {} storybook: C++ Dear ImGui components and "
      "their stories, drawn by a deterministic software renderer, so the same arguments always "
      "give the same image.\n\n"
      "Find stories with list_components and list_stories, and read get_story before changing "
      "args. Look with render, and compare themes, densities and scales with render_matrix. "
      "Check changes with run_tests and diff. Before writing or reviewing a component, read "
      "dsb://conventions; dsb://components/{{id}} holds a component's docs. When a tool "
      "misbehaves, get_logs shows what the server logged.{}{}\n\n"
      "{}",
      options.program, ReloadAdvice(options), GuiAdvice(options), WritingAdvice(options));
}

}  // namespace dsb::mcp_tools
