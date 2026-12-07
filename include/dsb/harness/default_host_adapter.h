#pragma once

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"

struct ImFont;

namespace dsb::harness {

/// The fonts DefaultHostAdapter loads into every story context, each with the Lucide icons
/// merged in (draw them with dsb::assets::IconUtf8 and the dsb::icons constants).
enum class DefaultFont {
  kBody,       ///< Inter Regular 14 px, the default font.
  kStrong,     ///< Inter SemiBold 14 px, for headings and emphasis.
  kMonospace,  ///< JetBrains Mono 13 px, for code, identifiers and numbers.
};

/// The host adapter stories are drawn with when a storybook registers none. A calm, neutral
/// look that matches the workbench, so components sit naturally inside the GUI:
///
/// - themes "dark" and "light" in untinted greys; accents "default" (monochrome: light grey on
///   dark, near-black on light), "violet", "teal", "amber" and "rose", used for check marks,
///   grabs, selection, focus and links; a selected tab shows by its background, without a
///   strip;
/// - densities "compact", "normal" and "spacious" scale paddings and spacing by 0.75, 1.0
///   and 1.25, rounded to whole pixels;
/// - the scale multiplies every size and the font size;
/// - the locale is not interpreted ("en" is the only one offered), nor is reduced motion:
///   stock ImGui widgets do not animate.
///
/// A value outside Modes() draws as Mode{}'s value on its axis (the dark theme, the default
/// accent, normal density), so a mode written for another host still draws.
class DefaultHostAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& mode) override;
  /// Fonts are rasterized on demand at the size the style asks for, so `scale` is applied by
  /// ApplyMode instead. Loading twice into the same context adds nothing.
  void LoadFonts(float scale) override;
  [[nodiscard]] ModeSpace Modes() const override;

  /// `font` in the current context's atlas, or null when LoadFonts has not run there.
  [[nodiscard]] static ImFont* Font(DefaultFont font);
};

}  // namespace dsb::harness
