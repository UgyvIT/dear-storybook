#include <format>
#include <string>
#include <vector>

#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/core/mode_parser.h"

#include "mode_tokens.h"

namespace dsb {
namespace {

using detail::ModeAxis;

// A bare word only if ParseMode would read it back as this axis; otherwise "axis=value".
std::string NameToken(ModeAxis axis, const std::string& value, const ModeSpace& space) {
  const bool other_token_type = value.find_first_of("=,") != std::string::npos
                                || EqualsIgnoreCaseAscii(value, "reduced-motion")
                                || EqualsIgnoreCaseAscii(value, "motion")
                                || detail::ParseScaleToken(value).has_value()
                                || detail::ParseViewportToken(value, space).has_value();
  int axes_with_name = 0;
  bool this_axis_has_it = false;
  for (const ModeAxis candidate :
       {ModeAxis::kTheme, ModeAxis::kDensity, ModeAxis::kAccent, ModeAxis::kLocale}) {
    if (detail::FindName(detail::AxisNames(space, candidate), value)) {
      ++axes_with_name;
      this_axis_has_it = this_axis_has_it || candidate == axis;
    }
  }
  if (!other_token_type && axes_with_name == 1 && this_axis_has_it) {
    return value;
  }
  return std::format("{}={}", detail::ModeAxisName(axis), value);
}

std::string ViewportToken(const Viewport& viewport, const ModeSpace& space) {
  const Viewport* preset = viewport.preset.empty() ? nullptr : space.FindViewport(viewport.preset);
  if (preset != nullptr && preset->width == viewport.width && preset->height == viewport.height) {
    return preset->preset;
  }
  return std::format("{}x{}", viewport.width, viewport.height);
}

}  // namespace

std::string FormatMode(const Mode& mode, const ModeSpace& space) {
  const Mode defaults = DefaultMode(space);
  std::vector<std::string> tokens{NameToken(ModeAxis::kTheme, mode.theme, space),
                                  NameToken(ModeAxis::kDensity, mode.density, space),
                                  std::to_string(mode.scale_percent)};
  if (mode.accent != defaults.accent) {
    tokens.push_back(NameToken(ModeAxis::kAccent, mode.accent, space));
  }
  if (mode.locale != defaults.locale) {
    tokens.push_back(NameToken(ModeAxis::kLocale, mode.locale, space));
  }
  if (!mode.viewport.IsAuto()) {
    tokens.push_back(ViewportToken(mode.viewport, space));
  }
  if (mode.reduced_motion) {
    tokens.emplace_back("reduced-motion");
  }
  return Join(tokens, ",");
}

std::string ModeId(const Mode& mode) {
  const Mode defaults;
  std::string id =
      std::format("{}-{}-{}", Slugify(mode.theme), Slugify(mode.density), mode.scale_percent);
  if (mode.accent != defaults.accent) {
    id += "-a." + Slugify(mode.accent);
  }
  if (mode.locale != defaults.locale) {
    id += "-l." + Slugify(mode.locale);
  }
  if (!mode.viewport.IsAuto()) {
    id += "-v."
          + (mode.viewport.preset.empty()
                 ? std::format("{}x{}", mode.viewport.width, mode.viewport.height)
                 : Slugify(mode.viewport.preset));
  }
  if (mode.reduced_motion) {
    id += "-rm";
  }
  return id;
}

}  // namespace dsb
