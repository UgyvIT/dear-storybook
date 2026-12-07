#pragma once

#include <string>
#include <string_view>

namespace dsb::services {

/// `line` without the terminal escapes compilers colour their output with: colours such as
/// "\x1b[1;31m", and the links GCC puts around an option's name with -fdiagnostics-urls=always,
/// "\x1b]8;;URL\x1b\\"; and without the other escapes a build script may print, such as the
/// "\x1b(B" of `tput sgr0`. An escape cut short at the end of the line is left out as far as it
/// goes; an ESC that starts no escape (one followed by a control character) is kept.
[[nodiscard]] std::string WithoutEscapes(std::string_view line);

}  // namespace dsb::services
