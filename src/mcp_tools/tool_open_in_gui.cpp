// open_in_gui: shows a story in the workbench window, for the user to look at and try.

#include <array>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/core/mode_parser.h"

#include "render_arguments.h"
#include "schemas.h"
#include "tool_arguments.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 3> kArguments{"story", "args", "mode"};

// What the window is opened with, checked as the window will apply it.
struct Opening {
  std::string story;
  std::string mode;  // canonical
  Json args;         // an object; empty keeps the story's
};

Expected<Opening> ReadOpening(const Json& arguments, const services::WorkbenchService& service) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> story = RequiredId(*reader, "story");
  if (!story) {
    return Unexpected(std::move(story).error());
  }
  Expected<Json> args = ReadArgs(arguments, *reader);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  const Expected<std::string> mode_text = reader->String("mode", "");
  if (!mode_text) {
    return Unexpected(mode_text.error());
  }
  const ModeSpace& space = service.Modes();
  const Expected<Mode> mode = ParseMode(*mode_text, space);
  if (!mode) {
    return Unexpected(mode.error());
  }
  // A window started detached cannot report a mistake, so the story, mode and args are tried
  // here first, in a session like the one the window opens.
  if (const auto session = service.OpenSession({.story = *story, .mode = *mode, .args = *args});
      !session) {
    return Unexpected(session.error());
  }
  return Opening{.story = std::move(story).value(),
                 .mode = FormatMode(*mode, space),
                 .args = args->is_null() ? Json::object() : std::move(args).value()};
}

ProcessSpec GuiCommand(const GuiLauncher& launcher, const Opening& opening) {
  ProcessSpec spec{.program = launcher.executable.string(),
                   .args = {"gui", "--story", opening.story, "--mode", opening.mode}};
  if (!opening.args.empty()) {
    spec.args.emplace_back("--args");
    spec.args.push_back(opening.args.dump());
  }
  spec.args.insert(spec.args.end(), launcher.options.begin(), launcher.options.end());
  return spec;
}

}  // namespace

mcp::Tool OpenInGuiTool(const services::WorkbenchService& service, GuiLauncher launcher) {
  return {.name = "open_in_gui",
          .title = "Open in the workbench",
          .description =
              "Opens the workbench window on the user's screen at a story, in a mode and with "
              "args, so that the user can look at it and try it with mouse and keyboard. Use it "
              "to show the user a result; to look yourself, use render.",
          .input_schema = schemas::OpenInGuiInput(),
          .output_schema = schemas::OpenInGuiOutput(),
          // Each call opens another window: not a read a client may repeat or allow unasked.
          .annotations = {.read_only = false, .destructive = false, .idempotent = false},
          .handler = [&service, launcher = std::move(launcher)](const Json& arguments) {
            const Expected<Opening> opening = ReadOpening(arguments, service);
            if (!opening) {
              return mcp::ToolResult::Failure(opening.error());
            }
            const Expected<int> pid = launcher.spawn(GuiCommand(launcher, *opening));
            if (!pid) {
              return mcp::ToolResult::Failure(pid.error());
            }
            return mcp::ToolResult::Success(Json{{"pid", *pid},
                                                 {"story", opening->story},
                                                 {"mode", opening->mode},
                                                 {"args", opening->args}});
          }};
}

}  // namespace dsb::mcp_tools
