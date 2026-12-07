#include "mode_request.h"

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

bool IsBlankModeEntry(std::string_view entry) {
  return std::ranges::all_of(Split(entry, ';'), IsBlankModeList);
}

Expected<bool> AsksForModes(std::span<const std::string> modes, const ModeAxisLists& axes) {
  const std::array<std::string_view, 6> lists{axes.themes,  axes.accents, axes.densities,
                                              axes.locales, axes.scales,  axes.viewports};
  if (!std::ranges::all_of(lists, IsBlankModeList)) {
    return true;
  }
  if (modes.empty()) {
    return false;
  }
  if (std::ranges::all_of(modes, IsBlankModeEntry)) {
    return MakeError(ErrorCode::kInvalidArgument,
                     "The mode expressions are empty; give one, such as 'dark,compact', or "
                     "leave them out for each story's own modes",
                     "modes");
  }
  return true;
}

Expected<std::vector<Mode>> ExpandDefaultModes(std::span<const std::string> default_modes,
                                               const ModeSpace& space) {
  Expected<std::vector<Mode>> modes = ExpandModeMatrix(default_modes, space);
  if (!modes) {
    Error error = std::move(modes).error();
    error.message = std::format(
        "The project's default modes do not fit the host: {}. Set defaultModes in {} to modes "
        "the host offers",
        error.message, kConfigFileName);
    error.context = "/defaultModes";
    return Unexpected(std::move(error));
  }
  return modes;
}

}  // namespace dsb::services
