#include "workbench_request.h"

#include <optional>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/core/mode_parser.h"

#include "common_options.h"
#include "page_address.h"

namespace dsb::cli {

Expected<app_ui::WorkbenchOptions> ResolveWorkbenchOptions(const WorkbenchRequest& request,
                                                           const CommandContext& context) {
  if (!request.story.empty()) {
    if (auto story = context.service->GetStory(request.story); !story) {
      return Unexpected(std::move(story).error());
    }
  }
  std::optional<Mode> mode;
  if (!request.mode.empty()) {
    Expected<Mode> parsed = ParseMode(request.mode, context.service->Modes());
    if (!parsed) {
      return Unexpected(std::move(parsed).error());
    }
    mode = std::move(parsed).value();
  }
  Expected<Json> args = ReadArgsOption(request.args, context);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  return app_ui::WorkbenchOptions{
      .program = std::string(context.program),
      .story = std::string(request.story),
      .mode = std::move(mode),
      .args = args->is_null() ? Json::object() : std::move(args).value(),
      .settings_dir = app_ui::Workbench::DefaultSettingsDirectory(context.program),
      .page_address = PageAddress()};
}

}  // namespace dsb::cli
