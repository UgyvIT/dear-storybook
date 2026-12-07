#pragma once

// The story, mode and props the `gui` and `screenshot-ui` commands open the workbench with.

#include <string>
#include <string_view>

#include "dsb/app_ui/workbench.h"
#include "dsb/base/expected.h"

#include "command_context.h"

namespace CLI {  // NOLINT(readability-identifier-naming): CLI11's namespace
class App;
}  // namespace CLI

namespace dsb::cli {

/// Adds --story, --mode and --args to `command`, writing into the strings given;
/// `default_story` tells, in --story's help, which story the command opens without one.
void AddWorkbenchRequestOptions(CLI::App& command, std::string& story, std::string& mode,
                                std::string& args, std::string_view default_story);

struct WorkbenchRequest {
  /// Empty: the workbench chooses: gui the story open when it last closed, else the first;
  /// screenshot-ui, which restores no settings, the first.
  std::string_view story{};
  /// Empty: gui the mode the workbench last closed in, else the default; screenshot-ui the
  /// default.
  std::string_view mode{};
  std::string_view args{};  ///< JSON text, or @file; empty: the story's own props.
};

/// The workbench options for `request`: the story must exist, the mode must parse against the
/// storybook's modes, and props must be JSON the story takes, given with a story. The settings
/// directory is the program's.
[[nodiscard]] Expected<app_ui::WorkbenchOptions> ResolveWorkbenchOptions(
    const WorkbenchRequest& request, const CommandContext& context);

}  // namespace dsb::cli
