#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/core/mode.h"

namespace dsb {

/// Alternatives for single axes from dedicated flags (--theme dark,light --scale 100,150).
/// Each is a comma-separated list; empty or blank (IsBlankModeList) means "not given".
struct ModeAxisLists {
  std::string themes{};
  std::string accents{};
  std::string densities{};
  std::string locales{};
  std::string scales{};
  std::string viewports{};

  bool operator==(const ModeAxisLists&) const = default;
};

/// Whether `list`, one expression or an axis list, names no mode: it holds nothing but spaces
/// and the ',' between tokens, which the expansion skips.
[[nodiscard]] bool IsBlankModeList(std::string_view list);

/// The largest number of modes one matrix may expand to.
inline constexpr std::size_t kMaxModeMatrixSize = 256;

/// Expands mode matrix expressions into the modes they describe. In an expression, tokens of
/// the same axis are alternatives and different axes combine as a cartesian product, so
/// "dark,light" with scales "100,150" is four modes while "light,compact,125" is one. The
/// axis lists add alternatives to every expression. Expressions -- separate entries or parts
/// separated by ';' -- are united; blank ones (IsBlankModeList) are left out.
///
/// The result has no duplicates and a stable order: expressions in turn, and within one the
/// axes vary in the order theme, accent, density, locale, scale, viewport, motion, the last
/// fastest. No expressions and no lists yield just `base`.
[[nodiscard]] Expected<std::vector<Mode>> ExpandModeMatrix(std::span<const std::string> expressions,
                                                           const ModeSpace& space,
                                                           const ModeAxisLists& lists,
                                                           const Mode& base);

/// ExpandModeMatrix on top of DefaultMode(space).
[[nodiscard]] Expected<std::vector<Mode>> ExpandModeMatrix(std::span<const std::string> expressions,
                                                           const ModeSpace& space,
                                                           const ModeAxisLists& lists = {});

}  // namespace dsb
