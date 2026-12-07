// `gui`: opens the workbench window.

#include <memory>

#include <CLI/CLI.hpp>

#include "dsb/cli/cli.h"

#include "cli_output.h"
#include "command_set.h"
#include "gui_launcher.h"
#include "workbench_request.h"

namespace dsb::cli {
void AddGuiCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<GuiCommand>();
  CLI::App* gui = root.add_subcommand("gui", "Open the workbench window");
  gui->add_option("--story", command->story,
                  "Story to open first (default: the one open when the workbench last closed)")
      ->type_name("STORY");
  gui->add_option("--mode", command->mode, "Mode, such as 'light,compact,phone'")
      ->type_name("MODE");
  gui->add_option("--args", command->args, "Props for the story of --story: JSON, or @file")
      ->type_name("JSON");
  // For smoke tests: close the window by itself after N frames.
  gui->add_option("--quit-after-frames", command->quit_after_frames)->group("");
  gui->final_callback([&line, command] { line.command = *command; });
}

int RunGuiCommand(const GuiCommand& command, const CommandContext& context) {
  Expected<app_ui::WorkbenchOptions> options = ResolveWorkbenchOptions(
      {.story = command.story, .mode = command.mode, .args = command.args}, context);
  if (!options) {
    return Fail(options.error(), context);
  }
  if (!HasWindow()) {
    // After the arguments, so that a mistake in them is reported the same in every build.
    static_cast<void>(
        Fail(Error{.code = ErrorCode::kUnsupported,
                   .message = "This storybook was built without the GUI; configure it with "
                              "-DDSB_BUILD_GUI=ON (the 'dev' preset does)"},
             context));
    return ToInt(ExitCode::kUnavailable);
  }
  const Expected<int> code = LaunchWorkbench(context.service, *options, command.quit_after_frames);
  if (!code) {
    return Fail(code.error(), context);
  }
  return *code;
}

}  // namespace dsb::cli
