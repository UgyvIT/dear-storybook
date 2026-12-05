#pragma once

#include <string_view>

namespace dsb::cli {

/// What decides whether output is coloured.
struct TerminalEnvironment {
  bool is_terminal = false;     ///< The stream goes to a terminal, not a file or a pipe.
  std::string_view no_color{};  ///< The value of NO_COLOR; empty when unset.
  std::string_view term{};      ///< The value of TERM; empty when unset.
};

/// Colour only for a terminal, unless the user opted out with a non-empty NO_COLOR
/// (https://no-color.org) or the terminal is "dumb".
[[nodiscard]] bool ShouldColour(const TerminalEnvironment& environment) noexcept;

/// ShouldColour() for this process's stdout. On Windows the console is first switched to
/// virtual terminal processing; a console that refuses (or no console at all) gets no colour.
/// Reads the environment, so call it at startup, before other threads exist.
[[nodiscard]] bool StdoutWantsColour();

}  // namespace dsb::cli
