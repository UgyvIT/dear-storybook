#pragma once

// Pieces the form fields share, so a text field, a select, a slider and a radio group line up
// and read alike in a form.

#include <string_view>

namespace demo::ui::detail {

/// The label above a field, in the small semibold font, followed by the field label gap instead
/// of the usual item spacing. Draws nothing for an empty label.
void FieldLabel(std::string_view text);

}  // namespace demo::ui::detail
