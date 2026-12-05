#pragma once

#include <span>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

namespace dsb::services {

/// The reader of `object`, located at `pointer` in its document, after checking that it is a
/// JSON object with no members outside `known`. Config files and requests are read through
/// it, so a misspelt member is refused (with the closest name) instead of silently ignored.
[[nodiscard]] Expected<JsonObjectReader> ObjectAt(const Json& object, std::string pointer,
                                                  std::span<const std::string_view> known);

}  // namespace dsb::services
