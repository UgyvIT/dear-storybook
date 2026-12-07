#include "mode_request.h"

#include <algorithm>
#include <string_view>

#include "dsb/base/strings.h"

namespace dsb::services {

bool IsBlankModeEntry(std::string_view entry) {
  const auto blank = [](std::string_view token) { return Trim(token).empty(); };
  return std::ranges::all_of(Split(entry, ';'), [&blank](std::string_view expression) {
    return std::ranges::all_of(Split(expression, ','), blank);
  });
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
