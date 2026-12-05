#pragma once

// The size of the workbench's own interface, as a percentage the user picks on top of the
// display's content scale: 125 draws every panel, font and control a quarter larger. The
// story's pixels are not affected; the canvas has its own zoom.

#include <array>
#include <span>

namespace dsb::app_ui {

inline constexpr int kDefaultUiScale = 100;
inline constexpr std::array<int, 8> kUiScaleSteps{80, 90, 100, 110, 125, 150, 175, 200};

/// The step after `percent`, or the largest; a value between steps goes to the next one up.
[[nodiscard]] int LargerUiScale(int percent) noexcept;

/// The step before `percent`, or the smallest; a value between steps goes to the next one down.
[[nodiscard]] int SmallerUiScale(int percent) noexcept;

/// Whether `percent` is one of kUiScaleSteps.
[[nodiscard]] bool IsUiScaleStep(int percent) noexcept;

/// The factor the interface is drawn at: the display's `content_scale` times `percent`.
[[nodiscard]] float InterfaceScale(float content_scale, int percent) noexcept;

}  // namespace dsb::app_ui
