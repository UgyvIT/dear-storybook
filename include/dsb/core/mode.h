#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb {

/// The size of the story canvas in logical pixels. Auto (0 x 0) fits the canvas to the story's
/// content.
struct Viewport {
  int width = 0;
  int height = 0;
  std::string preset{};  ///< "phone", "tablet", ... or empty for a custom size.

  [[nodiscard]] bool IsAuto() const noexcept { return width == 0 && height == 0; }
  bool operator==(const Viewport&) const = default;
};

/// The name of the content-sized viewport in mode strings.
inline constexpr std::string_view kAutoViewportName = "auto";

/// Bounds for scales and custom viewport sizes accepted anywhere a mode is read.
inline constexpr int kMinScalePercent = 25;
inline constexpr int kMaxScalePercent = 400;
inline constexpr int kMaxViewportExtent = 8192;

/// phone 390x844, tablet 820x1180, laptop 1366x768, desktop 1920x1080.
[[nodiscard]] std::vector<Viewport> DefaultViewportPresets();

/// One combination of the axes a component is drawn and tested in. Theme, accent, density and
/// locale are names the host adapter understands (see ModeSpace).
struct Mode {
  std::string theme = "dark";
  std::string accent = "default";
  std::string density = "normal";
  std::string locale = "en";
  int scale_percent = 100;
  Viewport viewport{};
  bool reduced_motion = false;

  bool operator==(const Mode&) const = default;
};

/// The values a host supports on each axis; drives the GUI pickers and validates mode strings.
/// The scales are suggestions for pickers; any scale in [kMinScalePercent, kMaxScalePercent]
/// is accepted.
struct ModeSpace {
  std::vector<std::string> themes{"dark", "light"};
  std::vector<std::string> accents{"default"};
  std::vector<std::string> densities{"compact", "normal", "spacious"};
  std::vector<std::string> locales{"en"};
  std::vector<int> scales{100, 125, 150, 200};
  std::vector<Viewport> viewports = DefaultViewportPresets();
  std::vector<std::string> backgrounds{"surface", "sunken", "frame", "transparent"};

  /// The viewport preset with this name (ASCII case-insensitive), or null.
  [[nodiscard]] const Viewport* FindViewport(std::string_view preset) const;
};

/// The mode that mode strings and matrices start from: Mode{}, except that each named axis
/// (theme, accent, density, locale) whose Mode{} value `space` does not offer takes the first
/// value `space` lists for it. With the default ModeSpace it is Mode{}; for a host whose themes
/// are "day" and "night" it is "day".
[[nodiscard]] Mode DefaultMode(const ModeSpace& space);

/// Fails when an axis of `mode` holds a value `space` does not offer, or a number is out of
/// bounds. The message names the axis and lists the valid values.
[[nodiscard]] Expected<void> ValidateMode(const Mode& mode, const ModeSpace& space);

}  // namespace dsb
