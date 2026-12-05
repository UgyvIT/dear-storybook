#pragma once

#include <string_view>

#include "dsb/describe/field.h"

namespace dsb::describe {

/// The kind of control that edits a field. The controls panel draws it; the JSON Schema
/// publishes it as "x-dsb-control" so other front ends can make the same choice.
enum class ControlHint {
  kCheckbox,   ///< bool
  kSlider,     ///< number with both a minimum and a maximum
  kDrag,       ///< number without a full range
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

/// Chooses the control for a field from its kind and metadata.
[[nodiscard]] ControlHint ChooseControl(const Field& field) noexcept;

/// Lower-case name: "checkbox", "slider", "drag", ...
[[nodiscard]] std::string_view ControlHintName(ControlHint hint) noexcept;

}  // namespace dsb::describe
