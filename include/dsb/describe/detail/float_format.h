#pragma once

#include <optional>
#include <string>

namespace dsb::describe::detail {

/// The double closest to the shortest decimal that round-trips `value` as a float:
/// 0.42F (stored as 0.4199999869...) becomes 0.42. JSON, schemas and snippets then show the
/// number the author wrote, and converting back to float restores the same bits.
[[nodiscard]] double ShortestFloat(float value) noexcept;

/// The float nearest `value`, as a conversion rounds: what ShortestFloat gave, back to the same
/// bits. That includes FLT_MAX, whose shortest spelling (3.4028235e+38) lies a little above it.
/// Infinities and NaN stay what they are. None for a finite value that would round to infinity.
[[nodiscard]] std::optional<float> NarrowToFloat(double value) noexcept;

/// Shortest round-trip decimal spelling of a float ("0.42", "140", "1e-07").
[[nodiscard]] std::string FormatFloat(float value);

/// Shortest round-trip decimal spelling of a double.
[[nodiscard]] std::string FormatDouble(double value);

}  // namespace dsb::describe::detail
