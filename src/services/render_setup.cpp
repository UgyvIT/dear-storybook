#include "render_setup.h"

#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/mode_parser.h"

namespace dsb::services {

Expected<std::string> ResolveBackground(std::string_view zone, const ModeSpace& space) {
  if (zone.empty()) {
    return std::string();
  }
  for (const std::string& known : space.backgrounds) {
    if (EqualsIgnoreCaseAscii(known, zone)) {
      return known;
    }
  }
  const std::vector<std::string_view> known(space.backgrounds.begin(), space.backgrounds.end());
  std::string message = std::format("Unknown background '{}'; ", zone);
  message += known.empty()
                 ? "the host offers none"
                 : std::format("expected one of: {}", Join(known, ", ")) + DidYouMean(zone, known);
  return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                          .message = std::move(message),
                          .context = std::string(zone)});
}

Expected<Mode> ResolveMode(std::string_view mode, std::string_view viewport,
                           const ModeSpace& space) {
  Expected<Mode> parsed = ParseMode(mode, space);
  if (!parsed || viewport.empty()) {
    return parsed;
  }
  // The explicit axis keeps a word like "light" from being taken for another axis, and a comma
  // from starting a token of another axis.
  if (viewport.find(',') != std::string_view::npos) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("'{}' is not one viewport; write a preset, auto or WxH", viewport),
                     "viewport");
  }
  return ParseMode(std::format("viewport={}", viewport), space, *parsed);
}

Expected<harness::SessionConfig> ResolveSessionConfig(const Mode& mode, const RenderSetup& setup,
                                                      HostAdapter& adapter) {
  const Expected<ForcedState> forced = ParseForcedState(setup.state);
  if (!forced) {
    return Unexpected(forced.error());
  }
  Expected<std::string> background = ResolveBackground(setup.background, adapter.Modes());
  if (!background) {
    return Unexpected(std::move(background).error());
  }
  return harness::SessionConfig{
      .mode = mode, .adapter = &adapter, .background = std::move(*background), .forced = *forced};
}

}  // namespace dsb::services
