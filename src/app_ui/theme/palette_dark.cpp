#include "theme/color.h"
#include "theme/palettes.h"

namespace dsb::app_ui {
namespace {

constexpr ImVec4 kAccent = Hex(0x6C8CFF);
constexpr ImVec4 kMuted = Hex(0x6B7488);

constexpr Palette kDark{
    .bg_app = Hex(0x0F1115),
    .bg_panel = Hex(0x151821),
    .bg_raised = Hex(0x1C202B),
    .bg_sunken = Hex(0x0B0D11),
    .bg_hover = Hex(0x232838),
    .bg_selected = WithAlpha(kAccent, 0.22F),
    .border_subtle = Hex(0x262B38),
    .border_strong = Hex(0x353C4D),
    .text_primary = Hex(0xE6E9EF),
    .text_secondary = Hex(0xA3ABBD),
    .text_muted = kMuted,
    .accent = kAccent,
    .accent_hover = Hex(0x86A0FF),
    .text_on_accent = Hex(0x0B0D11),
    .success = Hex(0x3FB984),
    .warning = Hex(0xE5A63B),
    .danger = Hex(0xEF5F6B),
    .info = Hex(0x4DB5E8),
    .checker_a = Hex(0x1A1D26),
    .checker_b = Hex(0x20242F),
    .ruler_bg = Hex(0x12141B),
    .ruler_tick = Hex(0x3A4152),
    .ruler_text = kMuted,
    .shadow = Hex(0x000000, 0.45F),
};

}  // namespace

const Palette& DarkPalette() noexcept {
  return kDark;
}

}  // namespace dsb::app_ui
