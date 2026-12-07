#pragma once

#include <string_view>

#include "dsb/describe/field.h"

namespace dsb::describe {

/// The kind of control that edits a field. The controls panel draws it; the JSON Schema
/// publishes it as "x-dsb-control" so other front ends can make the same choice.
enum class ControlHint {
  kCheckbox,   ///< bool
  kSlider,     ///< number with both a minimum and a maximum, within half of what its type holds
  kDrag,       ///< number without a full range, or with one too wide for a slider
  kCombo,      ///< enum
  kText,       ///< single-line string
  kMultiline,  ///< string marked multiline()
  kSuggest,    ///< string with suggested options()
  kColor,      ///< colour
  kVec2,       ///< 2D vector
  kGroup,      ///< nested struct
  kOptional,   ///< std::optional
  kList,       ///< std::vector or std::span
};

/// Whether a slider can show the range [min, max] of a number of `kind`. ImGui's slider takes
/// at most half of what its type holds (it asserts otherwise): within +-2^62 for signed
/// integers, below 2^63 for unsigned ones, within +-DBL_MAX / 2 for floats, which it edits as
/// doubles. A NaN bound fails, but for an unsigned integer only the maximum counts: its minimum
/// is held at 0 or above anyway.
[[nodiscard]] bool SliderCanShow(FieldKind kind, double min, double max) noexcept;

/// Chooses the control for a field from its kind and metadata.
[[nodiscard]] ControlHint ChooseControl(const Field& field) noexcept;

/// Lower-case name: "checkbox", "slider", "drag", ...
[[nodiscard]] std::string_view ControlHintName(ControlHint hint) noexcept;

}  // namespace dsb::describe
