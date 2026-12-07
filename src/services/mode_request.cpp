#include "mode_request.h"

#include <algorithm>
#include <string_view>

#include "dsb/base/strings.h"

namespace dsb::services {

bool IsBlankModeEntry(std::string_view entry) {
  return std::ranges::all_of(Split(entry, ';'),
                             [](std::string_view part) { return Trim(part).empty(); });
}

Expected<bool> AsksForModes(std::span<const std::string> modes, const ModeAxisLists& axes) {
  if (axes != ModeAxisLists{}) {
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

}  // namespace dsb::services
