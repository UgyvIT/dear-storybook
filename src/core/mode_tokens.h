#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "dsb/core/mode.h"

namespace dsb::detail {

/// The axes of a mode, in canonical order.
enum class ModeAxis { kTheme, kAccent, kDensity, kLocale, kScale, kViewport, kMotion };

[[nodiscard]] std::string_view ModeAxisName(ModeAxis axis) noexcept;

/// The axis for an explicit "key=" prefix ("theme", "scale", ...), or nullopt.
[[nodiscard]] std::optional<ModeAxis> ModeAxisFromKey(std::string_view key) noexcept;

/// The names a named axis offers in `space` (themes, accents, densities or locales).
[[nodiscard]] std::span<const std::string> AxisNames(const ModeSpace& space, ModeAxis axis);

/// The entry of `names` equal to `word` ignoring ASCII case, in its own spelling.
[[nodiscard]] std::optional<std::string> FindName(std::span<const std::string> names,
                                                  std::string_view word);

/// "150" or "150%" -> 150. No bounds check.
[[nodiscard]] std::optional<int> ParseScaleToken(std::string_view token);

/// "390x844" (or "390X844") -> a custom viewport. No bounds check.
[[nodiscard]] std::optional<Viewport> ParseSizeToken(std::string_view token);

/// "auto", a preset of `space`, or a size.
[[nodiscard]] std::optional<Viewport> ParseViewportToken(std::string_view token,
                                                         const ModeSpace& space);

}  // namespace dsb::detail
