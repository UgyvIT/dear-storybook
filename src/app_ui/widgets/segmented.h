#pragma once

#include <span>
#include <string>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// A few mutually exclusive options side by side in one sunken track, the selected one raised:
/// for choices short enough to show all at once (a story theme, an enum of up to four values).
/// `selected` indexes `labels`; each segment is a separate item, so Tab and the arrow keys
/// reach it. Returns whether the selection changed.
bool Segmented(const Tokens& tokens, const char* id, std::span<const std::string> labels,
               int& selected);

}  // namespace dsb::app_ui
