#include "dsb/core/mode.h"

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"

#include "mode_tokens.h"

namespace dsb {
namespace {

using detail::ModeAxis;

// The named axes of `mode` with their values, as `Mode` holds them.
template <typename M>
auto NamedAxes(M& mode) {
  return std::array{
      std::pair{ModeAxis::kTheme, &mode.theme}, std::pair{ModeAxis::kAccent, &mode.accent},
      std::pair{ModeAxis::kDensity, &mode.density}, std::pair{ModeAxis::kLocale, &mode.locale}};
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
  for (const auto& [axis, value] : NamedAxes(mode)) {
    const std::span<const std::string> offered = detail::AxisNames(space, axis);
    if (std::ranges::find(offered, *value) == offered.end()) {
      *value = offered.front();
    }
  }
  return mode;
}

Expected<void> ValidateMode(const Mode& mode, const ModeSpace& space) {
  for (const auto& [axis, value] : NamedAxes(mode)) {
    const std::span<const std::string> valid = detail::AxisNames(space, axis);
    if (std::ranges::find(valid, *value) == valid.end()) {
      const std::string_view name = detail::ModeAxisName(axis);
      return MakeError(ErrorCode::kInvalidArgument, detail::UnknownNameMessage(name, *value, valid),
                       std::string(name));
    }
  }
  if (mode.scale_percent < kMinScalePercent || mode.scale_percent > kMaxScalePercent) {
    return MakeError(ErrorCode::kInvalidArgument,
                     detail::ScaleOutOfRange(std::to_string(mode.scale_percent)), "scale");
  }
  const Viewport& viewport = mode.viewport;
  const auto in_bounds = [](int extent) { return extent > 0 && extent <= kMaxViewportExtent; };
  if (!viewport.IsAuto() && (!in_bounds(viewport.width) || !in_bounds(viewport.height))) {
    return MakeError(
        ErrorCode::kInvalidArgument,
        detail::ViewportOutOfRange(std::format("{}x{}", viewport.width, viewport.height)),
        "viewport");
  }
  return {};
}

}  // namespace dsb
