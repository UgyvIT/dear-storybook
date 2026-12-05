#pragma once

#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/mode.h"

namespace dsb {

/// Parses a mode string such as "light,compact,150" on top of `base`. Tokens are
/// comma-separated, in any order, ASCII case-insensitive:
///
///   150, 150%                   scale
///   390x844, phone, auto        viewport (a size, a preset of `space`, or content-sized)
///   reduced-motion, motion      reduced motion on or off
///   theme=light, density=...    an explicit axis: theme, accent, density, locale, scale,
///                               viewport
///   light, compact, ...         a bare word, looked up in the themes, densities, accents and
///                               locales of `space`
///
/// Unknown and ambiguous words, an axis given twice, and out-of-bounds numbers are errors whose
/// message lists the valid values. Names are stored in the spelling `space` uses.
[[nodiscard]] Expected<Mode> ParseMode(std::string_view text, const ModeSpace& space,
                                       const Mode& base);

/// ParseMode on top of DefaultMode(space).
[[nodiscard]] Expected<Mode> ParseMode(std::string_view text, const ModeSpace& space);

/// The canonical mode string: theme, density and scale always, then every other axis that
/// differs from DefaultMode(space). ParseMode(FormatMode(m, space), space) == m.
[[nodiscard]] std::string FormatMode(const Mode& mode, const ModeSpace& space);

/// A file-name-safe id for snapshot files: "<theme>-<density>-<scale>", then "-a.<accent>",
/// "-l.<locale>", "-v.<preset or WxH>" and "-rm" for axes that differ from Mode{}.
/// Examples: "dark-normal-100", "light-compact-150", "dark-normal-100-v.phone".
[[nodiscard]] std::string ModeId(const Mode& mode);

}  // namespace dsb
