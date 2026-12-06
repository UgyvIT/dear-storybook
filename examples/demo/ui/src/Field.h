#pragma once

// Pieces the form fields share, so a text field, a select, a slider and a radio group line up
// and read alike in a form: the label above, the box, and the helper or error text below.

#include <string_view>

#include <imgui.h>

namespace demo::ui::detail {

/// The label above a field, in the small semibold font, followed by the field label gap instead
/// of the usual item spacing. Draws nothing for an empty label.
void FieldLabel(std::string_view text);

/// A label with a reading at its right end, such as a slider's value or a progress bar's
/// percentage: one line `width` wide in the small size, followed by the field label gap. The
/// label is cut to leave the reading its room; `label_font` gives its weight. An empty reading
/// leaves the label the whole line.
void FieldLabelLine(std::string_view label, std::string_view reading, float width,
                    ImFont* label_font);

/// `logical` pixels at the theme's scale, or the available width for 0.
[[nodiscard]] float FieldWidth(float logical);

/// What a field box shows: its outline follows the interaction, and an error wins.
struct FieldLook {
  bool hovered = false;
  bool active = false;   ///< Being edited, or its popup is open.
  bool invalid = false;  ///< The field has an error.
};

/// The box of a text field or a select: a well with an outline.
void DrawFieldBox(ImDrawList& list, ImVec2 min, ImVec2 max, const FieldLook& look);

/// The line under a field.
struct FieldNote {
  std::string_view helper{};
  std::string_view error{};    ///< Shown in the danger tone instead of the helper.
  std::string_view counter{};  ///< At the right end, such as "12 / 40".
};

/// Draws `note` as one line of small text, `width` wide. Call it right after the field's box,
/// with the box submitted under PushStyleVar(ItemSpacing) of the field helper gap.
void FieldNoteLine(const FieldNote& note, float width);

}  // namespace demo::ui::detail
