#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/core/mode.h"
#include "dsb/core/mode_matrix.h"

namespace dsb::services {

/// Whether an entry of a mode expression list names no mode: it holds nothing but spaces, the
/// ';' between expressions and the ',' between their tokens, all of which the parser skips.
[[nodiscard]] bool IsBlankModeEntry(std::string_view entry);

/// Whether a request names modes of its own, to use instead of a story's or the project's: a
/// mode expression or an axis list. Expressions that are all blank, such as --modes "$MODES"
/// with MODES unset, name none, and are refused rather than read as the default mode alone. A
/// blank axis list (IsBlankModeList) names none either, and counts as not given, as an empty
/// one does.
[[nodiscard]] Expected<bool> AsksForModes(std::span<const std::string> modes,
                                          const ModeAxisLists& axes);

/// The project's default modes, defaultModes in dearstorybook.json, expanded in `space`. A mode
/// the host does not offer fails with an error that says where it came from: nobody typed it,
/// and a host whose themes are not "dark" and "light" must list its own there.
[[nodiscard]] Expected<std::vector<Mode>> ExpandDefaultModes(
    std::span<const std::string> default_modes, const ModeSpace& space);

}  // namespace dsb::services
