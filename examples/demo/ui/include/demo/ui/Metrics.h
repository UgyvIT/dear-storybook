#pragma once

#include <array>
#include <cstddef>

#include "demo/ui/Size.h"

namespace demo::ui {

/// The measurements of a control of one Size. Lengths are pixels at the theme's scale; the font
/// size is unscaled, because Dear ImGui scales fonts itself (style.FontScaleMain, which
/// ApplyImGuiStyle sets).
struct ControlMetrics {
  float height = 0.0F;
  float paddingX = 0.0F;  ///< Between the border and the content.
  float gap = 0.0F;       ///< Between an icon and the label.
  float rounding = 0.0F;
  float fontSize = 0.0F;  ///< Unscaled.
};

/// The measurements of badges, in the same units as ControlMetrics.
struct BadgeMetrics {
  float height = 0.0F;
  float paddingX = 0.0F;
  float dotSize = 0.0F;   ///< The diameter of the status dot.
  float gap = 0.0F;       ///< Between the dot and the text.
  float fontSize = 0.0F;  ///< Unscaled.
};

/// The type scale. Font sizes are unscaled, because Dear ImGui scales fonts itself.
struct TypeScale {
  float caption = 0.0F;  ///< Badges and hints.
  float small = 0.0F;    ///< Field labels, descriptions and helper text.
  float body = 0.0F;
  float large = 0.0F;  ///< Titles.
};

/// The track of a switch of one Size.
struct SwitchMetrics {
  float width = 0.0F;
  float height = 0.0F;
};

/// The measurements of checkboxes, radio buttons and switches.
struct ToggleMetrics {
  float box = 0.0F;  ///< The side of a checkbox and the diameter of a radio button.
  float gap = 0.0F;  ///< Between the control and its label.
  std::array<SwitchMetrics, kSizeCount> switches{};

  [[nodiscard]] const SwitchMetrics& ForSize(Size size) const noexcept {
    return switches[static_cast<std::size_t>(size)];
  }
};

/// The measurements of form fields: text fields, selects, sliders and radio groups.
struct FieldMetrics {
  float labelGap = 0.0F;     ///< Between the label above a field and the field.
  float helperGap = 0.0F;    ///< Between a field and the helper or error text under it.
  float sliderTrack = 0.0F;  ///< The height of a slider's track.
  float sliderThumb = 0.0F;  ///< The diameter of a slider's thumb.
};

/// The measurements of alerts and empty states.
struct FeedbackMetrics {
  float icon = 0.0F;              ///< Icons inline with body text, such as an alert's.
  float emptyIcon = 0.0F;         ///< The icon disc of an empty state.
  float emptyIconCompact = 0.0F;  ///< The same in a compact empty state.
  float emptyTextWidth = 0.0F;    ///< The widest an empty state's message wraps, for reading.
};

/// Every size of a theme at its density and scale.
struct Metrics {
  float spacing = 0.0F;       ///< Between neighbouring components.
  float padding = 0.0F;       ///< Inside containers: windows, popups, tooltips.
  float paddingLarge = 0.0F;  ///< Inside roomy containers: cards.
  float borderWidth = 0.0F;   ///< Control outlines.
  std::array<ControlMetrics, kSizeCount> controls{};
  BadgeMetrics badge{};
  TypeScale type{};
  ToggleMetrics toggle{};
  FieldMetrics field{};
  FeedbackMetrics feedback{};

  [[nodiscard]] const ControlMetrics& ForSize(Size size) const noexcept {
    return controls[static_cast<std::size_t>(size)];
  }
};

}  // namespace demo::ui
