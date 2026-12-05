#pragma once

#include <span>
#include <string>
#include <string_view>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The pill that opens a picker in the toolbar: `label` in muted text, `value` in primary text
/// and a chevron, so a row of them reads "Theme dark  Density normal". `open` draws it in its
/// pressed state while its popup is showing. Returns whether it was clicked.
/// The width PillButton takes for `label` and `value`, for laying out a row before drawing it.
[[nodiscard]] float PillButtonWidth(const Tokens& tokens, std::string_view label,
                                    std::string_view value);

bool PillButton(const Tokens& tokens, const char* id, std::string_view label,
                std::string_view value, bool open = false);

/// A pill that opens a list of `values` beneath it; `selected` indexes `values` and is marked
/// with a check. The keyboard opens it on the current value; Escape closes it unchanged.
/// Returns whether the selection changed.
bool PillDropdown(const Tokens& tokens, const char* id, std::string_view label,
                  std::span<const std::string> values, int& selected);

}  // namespace dsb::app_ui
