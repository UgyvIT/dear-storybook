#include "render_setup.h"

#include <format>
#include <string>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/mode_parser.h"

namespace dsb::services {
namespace {

Expected<void> CheckBackground(std::string_view zone, const ModeSpace& space) {
  if (zone.empty()) {
    return {};
  }
  for (const std::string& known : space.backgrounds) {
    if (EqualsIgnoreCaseAscii(known, zone)) {
      return {};
    }
  }
  const std::vector<std::string_view> known(space.backgrounds.begin(), space.backgrounds.end());
  std::string message =
      std::format("Unknown background '{}'; expected one of: {}", zone, Join(known, ", "));
  if (const auto closest = SuggestClosest(zone, known)) {
    message += std::format("; did you mean '{}'?", *closest);
  }
  return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                          .message = std::move(message),
                          .context = std::string(zone)});
}

}  // namespace

Expected<Mode> ResolveMode(std::string_view mode, std::string_view viewport,
                           const ModeSpace& space) {
  Expected<Mode> parsed = ParseMode(mode, space);
  if (!parsed || viewport.empty()) {
    return parsed;
  }
  // The explicit axis keeps a word like "light" from being taken for another axis.
  return ParseMode(std::format("viewport={}", viewport), space, *parsed);
}

Expected<harness::SessionConfig> ResolveSessionConfig(const Mode& mode, const RenderSetup& setup,
                                                      HostAdapter& adapter) {
  const Expected<ForcedState> forced = ParseForcedState(setup.state);
  if (!forced) {
    return Unexpected(forced.error());
  }
  if (Expected<void> valid = CheckBackground(setup.background, adapter.Modes()); !valid) {
    return Unexpected(std::move(valid).error());
  }
  return harness::SessionConfig{
      .mode = mode, .adapter = &adapter, .background = setup.background, .forced = *forced};
}

}  // namespace dsb::services
