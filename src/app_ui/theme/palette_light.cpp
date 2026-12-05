#include "theme/color.h"
#include "theme/palettes.h"

namespace dsb::app_ui {
namespace {

constexpr ImVec4 kAccent = Hex(0x3D5AFE);
// The design's #8089A0 reaches only 2.96:1 on bg_hover, where muted counts sit on hovered rows;
// this is the nearest grey that keeps 3:1 on every surface.
constexpr ImVec4 kMuted = Hex(0x7C859C);

constexpr Palette kLight{
    .bg_app = Hex(0xF4F5F8),
    .bg_panel = Hex(0xFFFFFF),
    .bg_raised = Hex(0xFFFFFF),
    .bg_sunken = Hex(0xECEEF3),
    .bg_hover = Hex(0xE9ECF3),
    .bg_selected = WithAlpha(kAccent, 0.14F),
    .border_subtle = Hex(0xE1E4EB),
    .border_strong = Hex(0xC9CEDA),
    .text_primary = Hex(0x1A1D26),
    .text_secondary = Hex(0x4A5165),
    .text_muted = kMuted,
    .accent = kAccent,
    // Hovering darkens on a light surface: the design's lighter #5C74FF gives white text only
    // 3.9:1, under the 4.5:1 that primary buttons need.
    .accent_hover = Hex(0x2F4BE6),
    .text_on_accent = Hex(0xFFFFFF),
    .success = Hex(0x1F9D68),
    .warning = Hex(0xB7791F),
    .danger = Hex(0xD43D4B),
    .info = Hex(0x1C8CC4),
    .checker_a = Hex(0xFFFFFF),
    .checker_b = Hex(0xEEF0F4),
    .ruler_bg = Hex(0xF0F2F6),
    .ruler_tick = Hex(0xB9C0CE),
    .ruler_text = kMuted,
    .shadow = Hex(0x1A1D26, 0.14F),
};

}  // namespace

const Palette& LightPalette() noexcept {
  return kLight;
}

}  // namespace dsb::app_ui
