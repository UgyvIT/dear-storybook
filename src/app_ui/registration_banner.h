#pragma once

// The banner under the toolbar that reports the stories the registry turned down at start
// (duplicate ids, nameless stories): nothing could report them while they registered.

#include <span>
#include <string>

#include <imgui.h>

#include "dsb/base/error.h"

#include "theme/tokens.h"

namespace dsb::app_ui {

/// One line about `errors`: the first error's message, and how many more there are.
[[nodiscard]] std::string RegistrationSummary(std::span<const Error> errors);

/// Every error on its own line, as "Copy details" copies them.
[[nodiscard]] std::string RegistrationDetails(std::span<const Error> errors);

/// The banner's height, at the current scale; with touch at least a tap target, as its buttons.
[[nodiscard]] float RegistrationBannerHeight(const Tokens& tokens);

/// Draws the banner across the workbench at `top`, below the toolbar. Returns whether it was
/// dismissed.
[[nodiscard]] bool DrawRegistrationBanner(const Tokens& tokens, std::span<const Error> errors,
                                          float top);

}  // namespace dsb::app_ui
