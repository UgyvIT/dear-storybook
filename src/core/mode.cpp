#include "dsb/core/mode.h"

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"

namespace dsb {
namespace {

Expected<void> CheckAxis(std::string_view axis, const std::string& value,
                         std::span<const std::string> valid) {
  if (std::ranges::find(valid, value) != valid.end()) {
    return {};
  }
  const std::vector<std::string_view> names(valid.begin(), valid.end());
  std::string message = std::format("Unknown {} '{}'", axis, value);
  if (const std::optional<std::string_view> closest = SuggestClosest(value, names)) {
    message += std::format("; did you mean '{}'?", *closest);
  }
  message += std::format(" (valid: {})", Join(names, ", "));
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(axis));
}

}  // namespace

std::vector<Viewport> DefaultViewportPresets() {
  return {
      {.width = 390, .height = 844, .preset = "phone"},
      {.width = 820, .height = 1180, .preset = "tablet"},
      {.width = 1366, .height = 768, .preset = "laptop"},
      {.width = 1920, .height = 1080, .preset = "desktop"},
  };
}

const Viewport* ModeSpace::FindViewport(std::string_view preset) const {
  const auto match = std::ranges::find_if(viewports, [preset](const Viewport& viewport) {
    return EqualsIgnoreCaseAscii(viewport.preset, preset);
  });
  return match == viewports.end() ? nullptr : &*match;
}

Mode DefaultMode(const ModeSpace& space) {
  Mode mode;
  for (const auto& [value, offered] :
       {std::pair{&mode.theme, &space.themes}, std::pair{&mode.accent, &space.accents},
        std::pair{&mode.density, &space.densities}, std::pair{&mode.locale, &space.locales}}) {
    if (!offered->empty() && std::ranges::find(*offered, *value) == offered->end()) {
      *value = offered->front();
    }
  }
  return mode;
}

Expected<void> ValidateMode(const Mode& mode, const ModeSpace& space) {
  for (const auto& [axis, value, valid] : {std::tuple{"theme", &mode.theme, &space.themes},
                                           std::tuple{"accent", &mode.accent, &space.accents},
                                           std::tuple{"density", &mode.density, &space.densities},
                                           std::tuple{"locale", &mode.locale, &space.locales}}) {
    if (auto checked = CheckAxis(axis, *value, *valid); !checked) {
      return checked;
    }
  }
  if (mode.scale_percent < kMinScalePercent || mode.scale_percent > kMaxScalePercent) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Scale {}% is outside {}%..{}%", mode.scale_percent,
                                 kMinScalePercent, kMaxScalePercent),
                     "scale");
  }
  const Viewport& viewport = mode.viewport;
  const auto in_bounds = [](int extent) { return extent > 0 && extent <= kMaxViewportExtent; };
  if (!viewport.IsAuto() && (!in_bounds(viewport.width) || !in_bounds(viewport.height))) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Viewport {}x{} is outside 1..{} pixels", viewport.width,
                                 viewport.height, kMaxViewportExtent),
                     "viewport");
  }
  return {};
}

}  // namespace dsb
