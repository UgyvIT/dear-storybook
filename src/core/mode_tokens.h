#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/mode.h"

namespace dsb::detail {

/// The bare words of the motion axis.
inline constexpr std::string_view kReducedMotionWord = "reduced-motion";
inline constexpr std::string_view kFullMotionWord = "motion";

/// The axes of a mode, in canonical order.
enum class ModeAxis { kTheme, kAccent, kDensity, kLocale, kScale, kViewport, kMotion };

[[nodiscard]] std::string_view ModeAxisName(ModeAxis axis) noexcept;

/// The axis for an explicit "key=" prefix ("theme", "scale", ...), or nullopt.
[[nodiscard]] std::optional<ModeAxis> ModeAxisFromKey(std::string_view key) noexcept;

/// The names a named axis offers in `space` (themes, accents, densities or locales). An axis
/// the space lists nothing on offers Mode{}'s value alone: the host does not vary it.
[[nodiscard]] std::span<const std::string> AxisNames(const ModeSpace& space, ModeAxis axis);

/// "Unknown theme 'ligth'; did you mean 'light'? (valid: dark, light)": `value` is not one of
/// the `valid` names of `axis`.
[[nodiscard]] std::string UnknownNameMessage(std::string_view axis, std::string_view value,
                                             std::span<const std::string> valid);

/// The entry of `names` equal to `word` ignoring ASCII case, in its own spelling.
[[nodiscard]] std::optional<std::string> FindName(std::span<const std::string> names,
                                                  std::string_view word);

/// "150" or "150%" -> 150. Positive numbers that fit an int only; no check of the scale range.
[[nodiscard]] std::optional<int> ParseScaleToken(std::string_view token);

/// "390x844" (or "390X844") -> a custom viewport. Positive numbers that fit an int only; no
/// check of the viewport range.
[[nodiscard]] std::optional<Viewport> ParseSizeToken(std::string_view token);

/// "auto", a preset of `space`, or a size.
[[nodiscard]] std::optional<Viewport> ParseViewportToken(std::string_view token,
                                                         const ModeSpace& space);

/// Whether `token` is written as a scale, digits with an optional '%', whatever its value.
[[nodiscard]] bool IsScaleShaped(std::string_view token) noexcept;
/// Whether `token` is written as a size, digits 'x' digits, whatever its values.
[[nodiscard]] bool IsSizeShaped(std::string_view token) noexcept;

/// The error message for a scale outside kMinScalePercent..kMaxScalePercent, `scale` as written
/// ("0", "0%").
[[nodiscard]] std::string ScaleOutOfRange(std::string_view scale);
/// The error message for a viewport outside 1..kMaxViewportExtent pixels, `size` as written
/// ("0x600").
[[nodiscard]] std::string ViewportOutOfRange(std::string_view size);

/// One token of a mode string, classified: the axis it sets and the value.
struct ModeToken {
  ModeAxis axis = ModeAxis::kTheme;
  std::string text{};  ///< As written, for messages.
  std::string name{};  ///< Theme, accent, density or locale in the space's spelling.
  int scale_percent = 0;
  Viewport viewport{};
  bool reduced_motion = false;

  bool operator==(const ModeToken& other) const;  // compares axis and value, not text
};

/// Classifies one token (see ParseMode for the syntax). Errors explain the valid values; a bare
/// word that could be the value of two axes is one.
[[nodiscard]] Expected<ModeToken> ReadModeToken(std::string_view token, const ModeSpace& space);

/// The token written with its axis, which reads back as nothing else: theme=light, scale=150,
/// viewport=phone, viewport=390x844, motion=reduced.
[[nodiscard]] std::string ExplicitModeToken(const ModeToken& token);

/// Sets the token's axis on `mode`.
void ApplyModeToken(const ModeToken& token, Mode& mode);

}  // namespace dsb::detail
