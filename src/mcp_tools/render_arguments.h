#pragma once

// Reading the arguments the drawing tools share.

#include <array>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/mode_matrix.h"
#include "dsb/services/dto_render.h"

namespace dsb::mcp_tools {

/// The interaction states a story can be forced into (see ForcedState).
inline constexpr std::array<std::string_view, 6> kForcedStates{"hover",    "pressed", "focus",
                                                               "disabled", "loading", "error"};

/// The range of maxImageSize: small enough for any client, large enough to read text.
inline constexpr long long kMinImageSide = 64;
inline constexpr long long kMaxImageSide = 4096;

/// The most columns a render_matrix sheet may have: wider sheets shrink every cell to
/// illegibility.
inline constexpr long long kMaxMatrixColumns = 16;

/// "args": an object of partial overrides of a story's args; null when absent.
[[nodiscard]] Expected<Json> ReadArgs(const Json& arguments, const JsonObjectReader& reader);

/// "args" (an object of partial overrides), "state" (a list of kForcedStates) and
/// "background" of `arguments`, read through `reader`. The services validate the values.
[[nodiscard]] Expected<services::RenderSetup> ReadRenderSetup(const Json& arguments,
                                                              const JsonObjectReader& reader);

/// "maxImageSize": the longest side images are scaled down to, kMinImageSide to kMaxImageSide;
/// `fallback` when absent, which the config allows past kMaxImageSide.
[[nodiscard]] Expected<int> ReadImageSide(const JsonObjectReader& reader, int fallback);

/// The list `key` joined with commas, the form mode expressions and axis lists take.
[[nodiscard]] Expected<std::string> ReadJoinedList(const JsonObjectReader& reader,
                                                   std::string_view key);

/// The axis lists "themes", "accents", "densities", "locales", "scales" and "viewports".
[[nodiscard]] Expected<ModeAxisLists> ReadModeAxes(const JsonObjectReader& reader);

}  // namespace dsb::mcp_tools
