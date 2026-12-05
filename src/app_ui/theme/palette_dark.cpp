#include "theme/color.h"
#include "theme/palettes.h"

namespace dsb::app_ui {
namespace {

// Neutral greys without a tint, and a monochrome accent: selection, focus and primary actions
// are light grey on dark, so colour is left to the status hues alone.
constexpr ImVec4 kAccent = Hex(0xEDEDED);
constexpr ImVec4 kMuted = Hex(0x7A7A7A);

constexpr Palette kDark{
    .bg_app = Hex(0x111111),
    .bg_panel = Hex(0x171717),
    .bg_raised = Hex(0x1F1F1F),
    .bg_sunken = Hex(0x0C0C0C),
    .bg_hover = Hex(0x252525),
    .bg_selected = Hex(0x2E2E2E),
    .border_subtle = Hex(0x262626),
    .border_strong = Hex(0x3A3A3A),
    .text_primary = Hex(0xEDEDED),
    .text_secondary = Hex(0xA8A8A8),
    .text_muted = kMuted,
    .accent = kAccent,
    .accent_hover = Hex(0xFFFFFF),
    .text_on_accent = Hex(0x111111),
    .success = Hex(0x5DB37E),
    .warning = Hex(0xD7A54A),
    .danger = Hex(0xE06C75),
    .info = Hex(0x8FA7BA),
    .checker_a = Hex(0x1C1C1C),
    .checker_b = Hex(0x242424),
    .ruler_bg = Hex(0x141414),
    .ruler_tick = Hex(0x3D3D3D),
    .ruler_text = kMuted,
    .shadow = Hex(0x000000, 0.5F),
};

}  // namespace

const Palette& DarkPalette() noexcept {
  return kDark;
}

}  // namespace dsb::app_ui
