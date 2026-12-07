#include <format>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/core/mode_parser.h"

#include "mode_tokens.h"

namespace dsb {
namespace {

using detail::ModeAxis;
using detail::ModeToken;

// `bare` when ParseMode reads it back as `token` and nothing else; otherwise the token with its
// axis, such as accent=light where a theme is called light too.
std::string Written(const ModeToken& token, std::string bare, const ModeSpace& space) {
  const Expected<ModeToken> read = detail::ReadModeToken(bare, space);
  return read && *read == token ? std::move(bare) : detail::ExplicitModeToken(token);
}

std::string NameToken(ModeAxis axis, const std::string& name, const ModeSpace& space) {
  return Written({.axis = axis, .name = name}, name, space);
}

std::string ViewportToken(const Viewport& viewport, const ModeSpace& space) {
  const Viewport* preset = viewport.preset.empty() ? nullptr : space.FindViewport(viewport.preset);
  if (preset != nullptr && preset->width == viewport.width && preset->height == viewport.height) {
    return Written({.axis = ModeAxis::kViewport, .viewport = viewport}, preset->preset, space);
  }
  // A preset the space sizes otherwise, or lacks, would read back at another size, or not at
  // all: the size is what the mode renders at.
  const Viewport size{.width = viewport.width, .height = viewport.height};
  return Written({.axis = ModeAxis::kViewport, .viewport = size},
                 std::format("{}x{}", size.width, size.height), space);
}

}  // namespace

std::string FormatMode(const Mode& mode, const ModeSpace& space) {
  const Mode defaults = DefaultMode(space);
  std::vector<std::string> tokens{
      NameToken(ModeAxis::kTheme, mode.theme, space),
      NameToken(ModeAxis::kDensity, mode.density, space),
      Written({.axis = ModeAxis::kScale, .scale_percent = mode.scale_percent},
              std::to_string(mode.scale_percent), space)};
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
    tokens.push_back(Written({.axis = ModeAxis::kMotion, .reduced_motion = true},
                             std::string(detail::kReducedMotionWord), space));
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
