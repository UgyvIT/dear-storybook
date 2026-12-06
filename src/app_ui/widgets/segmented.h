#pragma once

#include <span>
#include <string>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// A few mutually exclusive options side by side in one sunken track, the selected one raised:
/// for choices short enough to show all at once (a story theme, an enum of up to four values).
/// `selected` indexes `labels`; each segment is a separate item, so Tab and the arrow keys
/// reach it. With a `width`, the track fills it: equal segments where the widest label fits
/// one, otherwise each label with an equal share of the room left. Returns whether the
/// selection changed.
bool Segmented(const Tokens& tokens, const char* id, std::span<const std::string> labels,
               int& selected, float width = 0.0F);

/// How wide Segmented draws `labels` without a width: what they need.
[[nodiscard]] float SegmentedWidth(const Tokens& tokens, std::span<const std::string> labels);

}  // namespace dsb::app_ui
