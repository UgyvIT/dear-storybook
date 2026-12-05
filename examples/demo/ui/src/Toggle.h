#pragma once

// The layout the selection controls share (checkbox, radio button, switch): the control on the
// left, its label and an optional description on the right, and one item over all of it, so a
// click on the text toggles too and keyboard focus rings the whole row.

#include <string_view>

#include <imgui.h>

namespace demo::ui::detail {

/// What sits beside the control.
struct ToggleText {
  std::string_view label{};
  std::string_view description{};  ///< A quieter line under the label; may be empty.
  float fontSize = 0.0F;           ///< Of the label, unscaled.
};

/// Where the row put the control, and how the user interacts with it this frame.
struct ToggleRow {
  ImVec2 controlMin{};  ///< The control's top-left corner, on whole pixels.
  bool clicked = false;
  bool hovered = false;
  bool held = false;
};

/// Submits one item for a control of `control_size` followed by `text`, draws the text, and
/// returns where to draw the control: centred on the label's line. `id` is the item's Dear
/// ImGui id.
ToggleRow ToggleItem(const char* id, ImVec2 control_size, const ToggleText& text);

}  // namespace demo::ui::detail
