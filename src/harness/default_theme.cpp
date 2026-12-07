#include "default_theme.h"

#include <cmath>
#include <cstddef>
#include <span>
#include <string_view>

namespace dsb::harness {
namespace {

using Colours = std::span<ImVec4, static_cast<std::size_t>(ImGuiCol_COUNT)>;

ImVec4 Colour(Rgb rgb, float alpha = 1.0F) {
  const auto channel = [rgb](unsigned shift) {
    return static_cast<float>((rgb >> shift) & 0xFFU) / 255.0F;
  };
  return {channel(16U), channel(8U), channel(0U), alpha};
}

// How strongly the accent tints a surface. Light backgrounds need less to show the same
// emphasis.
struct Overlays {
  float selected;
  float selected_hovered;
  float selected_active;
  float pressed;
  float checked;
  float text_selection;
  float row_stripe;
  float modal_dim;
};

constexpr Overlays kDarkOverlays{.selected = 0.22F,
                                 .selected_hovered = 0.30F,
                                 .selected_active = 0.38F,
                                 .pressed = 0.40F,
                                 .checked = 0.18F,
                                 .text_selection = 0.35F,
                                 .row_stripe = 0.03F,
                                 .modal_dim = 0.55F};

constexpr Overlays kLightOverlays{.selected = 0.14F,
                                  .selected_hovered = 0.20F,
                                  .selected_active = 0.26F,
                                  .pressed = 0.22F,
                                  .checked = 0.12F,
                                  .text_selection = 0.25F,
                                  .row_stripe = 0.025F,
                                  .modal_dim = 0.30F};

void ApplySurfaces(const ThemePalette& p, Colours colours) {
  colours[ImGuiCol_Text] = Colour(p.text);
  colours[ImGuiCol_TextDisabled] = Colour(p.text_muted);
  colours[ImGuiCol_WindowBg] = Colour(p.surface);
  colours[ImGuiCol_ChildBg] = Colour(p.surface, 0.0F);
  colours[ImGuiCol_PopupBg] = Colour(p.raised);
  colours[ImGuiCol_Border] = Colour(p.border_strong);
  colours[ImGuiCol_BorderShadow] = Colour(0, 0.0F);
  colours[ImGuiCol_TitleBg] = Colour(p.raised);
  colours[ImGuiCol_TitleBgActive] = Colour(p.raised);
  colours[ImGuiCol_TitleBgCollapsed] = Colour(p.raised, 0.75F);
  colours[ImGuiCol_MenuBarBg] = Colour(p.raised);
  colours[ImGuiCol_ScrollbarBg] = Colour(p.surface, 0.0F);
  colours[ImGuiCol_ScrollbarGrab] = Colour(p.border_strong);
  colours[ImGuiCol_ScrollbarGrabHovered] = Colour(p.text_muted);
  colours[ImGuiCol_ScrollbarGrabActive] = Colour(p.text_muted);
  colours[ImGuiCol_Separator] = Colour(p.border);
  colours[ImGuiCol_TableHeaderBg] = Colour(p.control);
  colours[ImGuiCol_TableBorderStrong] = Colour(p.border_strong);
  colours[ImGuiCol_TableBorderLight] = Colour(p.border);
  colours[ImGuiCol_TableRowBg] = Colour(p.surface, 0.0F);
  colours[ImGuiCol_TreeLines] = Colour(p.border_strong);
  colours[ImGuiCol_DockingEmptyBg] = Colour(p.surface);
  colours[ImGuiCol_InputTextCursor] = Colour(p.text);
  colours[ImGuiCol_UnsavedMarker] = Colour(p.text);
  colours[ImGuiCol_NavWindowingHighlight] = Colour(p.text, 0.70F);
}

void ApplyControls(const ThemePalette& p, const Overlays& o, Colours colours) {
  colours[ImGuiCol_FrameBg] = Colour(p.frame);
  colours[ImGuiCol_FrameBgHovered] = Colour(p.frame_hovered);
  colours[ImGuiCol_FrameBgActive] = Colour(p.frame_active);
  colours[ImGuiCol_CheckboxSelectedBg] = Colour(p.accent, o.checked);
  colours[ImGuiCol_Button] = Colour(p.control);
  colours[ImGuiCol_ButtonHovered] = Colour(p.control_hovered);
  colours[ImGuiCol_ButtonActive] = Colour(p.accent, o.pressed);
  colours[ImGuiCol_Tab] = Colour(p.control);
  colours[ImGuiCol_TabHovered] = Colour(p.control_hovered);
  colours[ImGuiCol_TabSelected] = Colour(p.accent, o.selected);
  colours[ImGuiCol_TabSelectedOverline] = Colour(p.accent, 0.0F);  // the background marks it
  colours[ImGuiCol_TabDimmed] = Colour(p.control);
  colours[ImGuiCol_TabDimmedSelected] = Colour(p.accent, o.selected);
  colours[ImGuiCol_TabDimmedSelectedOverline] = Colour(p.accent, 0.0F);
}

void ApplyAccents(const ThemePalette& p, const Overlays& o, Colours colours) {
  colours[ImGuiCol_CheckMark] = Colour(p.accent);
  colours[ImGuiCol_SliderGrab] = Colour(p.accent);
  colours[ImGuiCol_SliderGrabActive] = Colour(p.accent_hovered);
  colours[ImGuiCol_Header] = Colour(p.accent, o.selected);
  colours[ImGuiCol_HeaderHovered] = Colour(p.accent, o.selected_hovered);
  colours[ImGuiCol_HeaderActive] = Colour(p.accent, o.selected_active);
  colours[ImGuiCol_SeparatorHovered] = Colour(p.accent, 0.60F);
  colours[ImGuiCol_SeparatorActive] = Colour(p.accent);
  colours[ImGuiCol_ResizeGrip] = Colour(p.accent, 0.0F);
  colours[ImGuiCol_ResizeGripHovered] = Colour(p.accent, 0.50F);
  colours[ImGuiCol_ResizeGripActive] = Colour(p.accent, 0.80F);
  colours[ImGuiCol_DockingPreview] = Colour(p.accent, 0.70F);
  colours[ImGuiCol_PlotLines] = Colour(p.accent);
  colours[ImGuiCol_PlotLinesHovered] = Colour(p.accent_hovered);
  colours[ImGuiCol_PlotHistogram] = Colour(p.accent);
  colours[ImGuiCol_PlotHistogramHovered] = Colour(p.accent_hovered);
  colours[ImGuiCol_TableRowBgAlt] = Colour(p.text, o.row_stripe);
  colours[ImGuiCol_TextLink] = Colour(p.accent);
  colours[ImGuiCol_TextSelectedBg] = Colour(p.accent, o.text_selection);
  colours[ImGuiCol_DragDropTarget] = Colour(p.accent);
  colours[ImGuiCol_DragDropTargetBg] = Colour(p.accent, 0.10F);
  colours[ImGuiCol_NavCursor] = Colour(p.accent);
  colours[ImGuiCol_NavWindowingDimBg] = Colour(0, 0.20F);
  colours[ImGuiCol_ModalWindowDimBg] = Colour(p.dark ? 0x000000 : p.text, o.modal_dim);
}

ImVec2 Spacing(float x, float y, float density) {
  return {std::round(x * density), std::round(y * density)};
}

}  // namespace

void ApplyPalette(const ThemePalette& palette, ImGuiStyle& style) {
  const Overlays& overlays = palette.dark ? kDarkOverlays : kLightOverlays;
  const Colours colours(style.Colors);
  ApplySurfaces(palette, colours);
  ApplyControls(palette, overlays, colours);
  ApplyAccents(palette, overlays, colours);
}

void ApplyMetrics(float density, ImGuiStyle& style) {
  style.WindowPadding = Spacing(12.0F, 12.0F, density);
  style.FramePadding = Spacing(8.0F, 5.0F, density);
  style.ItemSpacing = Spacing(8.0F, 6.0F, density);
  style.ItemInnerSpacing = Spacing(6.0F, 4.0F, density);
  style.CellPadding = Spacing(6.0F, 4.0F, density);
  style.IndentSpacing = 16.0F;
  style.ScrollbarSize = 12.0F;
  style.GrabMinSize = 10.0F;
  style.WindowRounding = 6.0F;
  style.ChildRounding = 6.0F;
  style.PopupRounding = 6.0F;
  style.FrameRounding = 4.0F;
  style.GrabRounding = 3.0F;
  style.TabRounding = 4.0F;
  style.ScrollbarRounding = 6.0F;
  style.WindowBorderSize = 0.0F;
  style.ChildBorderSize = 1.0F;
  style.PopupBorderSize = 1.0F;
  style.FrameBorderSize = 1.0F;
  style.TabBorderSize = 0.0F;
  style.WindowTitleAlign = ImVec2(0.0F, 0.5F);
  style.DisabledAlpha = 0.5F;
}

float DensityFactor(std::string_view density) noexcept {
  if (density == "compact") {
    return 0.75F;
  }
  if (density == "spacious") {
    return 1.25F;
  }
  return 1.0F;
}

}  // namespace dsb::harness
