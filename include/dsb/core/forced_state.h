#pragma once

#include <string>
#include <string_view>

#include "dsb/base/expected.h"

namespace dsb {

/// Interaction states forced onto a story's primary target (see Ctx::MarkTarget), so hover,
/// focus or disabled looks can be reviewed and snapshot without driving the mouse.
struct ForcedState {
  bool hover = false;
  bool pressed = false;
  bool focus = false;
  bool disabled = false;
  bool loading = false;
  bool error = false;

  [[nodiscard]] bool Any() const noexcept {
    return hover || pressed || focus || disabled || loading || error;
  }
  bool operator==(const ForcedState&) const = default;
};

/// Parses "hover,disabled" (comma-separated, any order, ASCII case-insensitive; empty or
/// "none" is no forced state). Unknown names are errors listing the valid ones.
[[nodiscard]] Expected<ForcedState> ParseForcedState(std::string_view text);

/// The canonical spelling: "hover,focus", or "none".
[[nodiscard]] std::string FormatForcedState(const ForcedState& state);

}  // namespace dsb
