#include "theme/color.h"
#include "theme/palettes.h"

namespace dsb::app_ui {
namespace {

// The dark palette's counterpart: neutral greys, a near-black accent, colour only for status.
constexpr ImVec4 kAccent = Hex(0x1C1C1C);
constexpr ImVec4 kMuted = Hex(0x737373);

constexpr Palette kLight{
    .bg_app = Hex(0xF5F5F5),
    .bg_panel = Hex(0xFFFFFF),
    .bg_raised = Hex(0xFFFFFF),
    .bg_sunken = Hex(0xEDEDED),
    .bg_hover = Hex(0xEBEBEB),
    .bg_selected = Hex(0xE2E2E2),
    .border_subtle = Hex(0xE5E5E5),
    .border_strong = Hex(0xCCCCCC),
    .text_primary = Hex(0x171717),
    .text_secondary = Hex(0x525252),
    .text_muted = kMuted,
    .accent = kAccent,
    .accent_hover = Hex(0x000000),
    .text_on_accent = Hex(0xFFFFFF),
    .success = Hex(0x2E8555),
    .warning = Hex(0x9A6512),
    .danger = Hex(0xC23B47),
    .info = Hex(0x3F6A88),
    .checker_a = Hex(0xFFFFFF),
    .checker_b = Hex(0xEFEFEF),
    .ruler_bg = Hex(0xF2F2F2),
    .ruler_tick = Hex(0xBDBDBD),
    .ruler_text = kMuted,
    .shadow = Hex(0x000000, 0.14F),
};

}  // namespace

const Palette& LightPalette() noexcept {
  return kLight;
}

}  // namespace dsb::app_ui
