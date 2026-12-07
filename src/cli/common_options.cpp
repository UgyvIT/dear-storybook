#include "common_options.h"

#include <filesystem>
#include <string>
#include <string_view>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"

#include "cli_output.h"

namespace dsb::cli {

CLI::Validator NonEmptyPath() {
  // No description: the help keeps showing the option's own type name, such as FILE.
  return {[](const std::string& value) { return value.empty() ? "must not be empty" : ""; }, ""};
}

void AddStorySetupOptions(CLI::App& command, const StorySetupOptions& options) {
  command.add_option("--mode", *options.mode, "Mode, e.g. 'light,compact,150' (default: dark)")
      ->type_name("MODE");
  command.add_option("--args", *options.args, "Args overrides as JSON, or @file.json")
      ->type_name("JSON");
  command
      .add_option("--state", *options.state,
                  "Forced states: hover, pressed, focus, disabled, loading, error")
      ->type_name("STATES");
  command.add_option("--viewport", *options.viewport, "phone, tablet, 800x600 or auto")
      ->type_name("VIEWPORT");
  command
      .add_option("--background", *options.background,
                  "Background zone: surface, sunken, frame or transparent")
      ->type_name("ZONE");
}

Expected<Json> ReadArgsOption(std::string_view text, const CommandContext& context) {
  if (text.empty()) {
    return Json();
  }
  if (!text.starts_with('@')) {
    Expected<Json> parsed = ParseJson(text);
    if (!parsed) {
      parsed.error().message = "Invalid --args JSON: " + parsed.error().message;
    }
    return parsed;
  }
  const std::filesystem::path path = ResolvePath(text.substr(1), context);
  const Expected<std::string> file = ReadTextFile(path);
  if (!file) {
    return Unexpected(file.error());
  }
  Expected<Json> parsed = ParseJson(*file);
  if (!parsed) {
    parsed.error().message =
        "Invalid args JSON in " + path.string() + ": " + parsed.error().message;
  }
  return parsed;
}

}  // namespace dsb::cli
