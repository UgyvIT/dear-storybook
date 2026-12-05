#pragma once

#include <string_view>

#include "dsb/services/dto_discovery.h"

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Room of `unscaled` pixels between the last item's bottom and the next item's top, the item
/// spacing included (so never less than twice the spacing).
void DocsGap(const Tokens& tokens, float unscaled);

/// The head of a docs page: the component's name as the title, its path under it, muted
/// ("Display / Status badge / Long text").
void DocsTitle(const Tokens& tokens, const services::StoryInfo& info);

/// A section's heading ("Props"), with the room that sets sections apart above it and a
/// smaller one below.
void DocsSection(const Tokens& tokens, std::string_view title);

/// DocsSection with a ghost "Copy" button at the right end of `width`, saying "Copied" while
/// `copied`. Returns whether the button was clicked (or pressed with the keyboard).
[[nodiscard]] bool DocsSectionWithCopy(const Tokens& tokens, std::string_view title, bool copied,
                                       float width);

}  // namespace dsb::app_ui
