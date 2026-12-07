#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "dsb/describe/field_value.h"

namespace dsb::describe {

/// "#RRGGBB", or "#RRGGBBAA" when alpha is below 1. Channels are clamped to 0..1 (NaN counts as
/// 0) and rounded to the nearest 8-bit value; use the JSON array form where precision matters.
[[nodiscard]] std::string FormatHexColor(const Color4& color);

/// Parses "#RRGGBB" or "#RRGGBBAA" (hex digits in either case). Anything else is nullopt.
[[nodiscard]] std::optional<Color4> ParseHexColor(std::string_view text);

}  // namespace dsb::describe
