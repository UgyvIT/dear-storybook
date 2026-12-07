// `screenshot-ui`: draws the workbench into a PNG without opening a window. Hidden from
// --help: it is a developer aid, used for the README's screenshot.

#include <charconv>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <CLI/CLI.hpp>

#include "dsb/app_ui/workbench_screenshot.h"
#include "dsb/image/png.h"

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"
#include "workbench_request.h"

namespace dsb::cli {
namespace {

std::optional<int> ParseSide(std::string_view text) {
  int value = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc{} || end != text.data() + text.size()) {
    return std::nullopt;
  }
  return value;
}

// "1440x900" as a window size; the bounds are the screenshot's to check.
Expected<app_ui::WindowSize> ParseWindowSize(std::string_view text) {
  const std::size_t x = text.find('x');
  const std::optional<int> width =
      x == std::string_view::npos ? std::nullopt : ParseSide(text.substr(0, x));
  const std::optional<int> height =
      x == std::string_view::npos ? std::nullopt : ParseSide(text.substr(x + 1));
  if (!width || !height) {
    return Unexpected(
        Error{.code = ErrorCode::kInvalidArgument,
              .message = std::format("'{}' is not a size; write WxH, such as 1440x900", text)});
  }
  return app_ui::WindowSize{.width = *width, .height = *height};
}

Expected<app_ui::ScreenshotOptions> ResolveScreenshot(const ScreenshotUiCommand& command,
                                                      const CommandContext& context) {
  Expected<app_ui::WorkbenchOptions> workbench = ResolveWorkbenchOptions(
      {.story = command.story, .mode = command.mode, .args = command.args}, context);
  if (!workbench) {
    return Unexpected(std::move(workbench).error());
  }
  const Expected<app_ui::WindowSize> size = ParseWindowSize(command.size);
  if (!size) {
    return Unexpected(size.error());
  }
  return app_ui::ScreenshotOptions{.workbench = std::move(workbench).value(),
                                   .size = *size,
                                   .light = command.theme == "light",
                                   .scale = command.scale};
}

}  // namespace

void AddScreenshotUiCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<ScreenshotUiCommand>();
  CLI::App* shot = root.add_subcommand("screenshot-ui", "Draw the workbench into a PNG file");
  shot->group("");  // hidden from --help
  shot->add_option("--story", command->story,
                   "Story to show (default: the one open when the workbench last closed)")
      ->type_name("STORY");
  shot->add_option("--mode", command->mode, "The story's mode, such as 'light,compact'")
      ->type_name("MODE");
  shot->add_option("--args", command->args, "Props for the story of --story: JSON, or @file")
      ->type_name("JSON");
  shot->add_option("--size", command->size, "Window size")->type_name("WxH")->capture_default_str();
  shot->add_option("--theme", command->theme, "The workbench's theme")
      ->check(CLI::IsMember({"dark", "light"}))
      ->capture_default_str();
  shot->add_option("--scale", command->scale, "Content scale, such as 2 for a HiDPI screen")
      ->capture_default_str();
  shot->add_option("-o,--output", command->output, "PNG file")
      ->required()
      ->type_name("FILE.png")
      ->check(NonEmptyPath());
  shot->final_callback([&line, command] { line.command = *command; });
}

int RunScreenshotUiCommand(const ScreenshotUiCommand& command, const CommandContext& context) {
  const Expected<app_ui::ScreenshotOptions> options = ResolveScreenshot(command, context);
  if (!options) {
    return Fail(options.error(), context);
  }
  const Expected<Image> image = app_ui::RenderWorkbenchScreenshot(*context.service, *options);
  if (!image) {
    return Fail(image.error(), context);
  }
  const std::filesystem::path png = ResolvePath(command.output, context);
  if (Expected<void> written = WritePngFile(png, *image); !written) {
    return Fail(written.error(), context);
  }
  *context.out << std::format("{} ({}x{})\n", png.string(), image->Width(), image->Height());
  return 0;
}

}  // namespace dsb::cli
