#include "render_arguments.h"

#include <format>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"

namespace dsb::mcp_tools {

Expected<Json> ReadArgs(const Json& arguments, const JsonObjectReader& reader) {
  if (!reader.Has("args")) {
    return Json();
  }
  const Json& args = arguments.at("args");
  if (!args.is_object()) {
    return Unexpected(
        Error{.code = ErrorCode::kInvalidArgument,
              .message = "'args' must be an object of the props to change, as get_story's schema "
                         "describes them",
              .context = reader.PointerTo("args")});
  }
  return args;
}

Expected<std::string> ReadJoinedList(const JsonObjectReader& reader, std::string_view key) {
  Expected<std::vector<std::string>> items = reader.StringArray(key);
  if (!items) {
    return Unexpected(std::move(items).error());
  }
  return Join(*items, ",");
}

Expected<services::RenderSetup> ReadRenderSetup(const Json& arguments,
                                                const JsonObjectReader& reader) {
  Expected<Json> args = ReadArgs(arguments, reader);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  Expected<std::string> state = ReadJoinedList(reader, "state");
  if (!state) {
    return Unexpected(std::move(state).error());
  }
  Expected<std::string> background = reader.String("background", "");
  if (!background) {
    return Unexpected(std::move(background).error());
  }
  return services::RenderSetup{.args = std::move(args).value(),
                               .state = std::move(state).value(),
                               .background = std::move(background).value()};
}

Expected<int> ReadImageSide(const JsonObjectReader& reader, int fallback) {
  if (!reader.Has("maxImageSize")) {
    return fallback;  // mcp.imageMaxSide, which the config checked against its own, wider range
  }
  const Expected<long long> side = reader.Int("maxImageSize", fallback);
  if (!side) {
    return Unexpected(side.error());
  }
  if (*side < kMinImageSide || *side > kMaxImageSide) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("'maxImageSize' must be {} to {} pixels",
                                                   kMinImageSide, kMaxImageSide),
                            .context = reader.PointerTo("maxImageSize")});
  }
  return static_cast<int>(*side);
}

Expected<ModeAxisLists> ReadModeAxes(const JsonObjectReader& reader) {
  ModeAxisLists axes;
  for (const auto& [key, list] :
       {std::pair{"themes", &axes.themes}, std::pair{"accents", &axes.accents},
        std::pair{"densities", &axes.densities}, std::pair{"locales", &axes.locales},
        std::pair{"scales", &axes.scales}, std::pair{"viewports", &axes.viewports}}) {
    Expected<std::string> joined = ReadJoinedList(reader, key);
    if (!joined) {
      return Unexpected(std::move(joined).error());
    }
    *list = std::move(joined).value();
  }
  return axes;
}

}  // namespace dsb::mcp_tools
