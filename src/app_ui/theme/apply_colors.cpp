#include <span>

#include "theme/apply_theme.h"
#include "theme/color.h"

namespace dsb::app_ui {
namespace {

using Slots = std::span<ImVec4, ImGuiCol_COUNT>;

ImVec4 Clear(const Palette& p) {
  return WithAlpha(p.bg_app, 0.0F);
}

void ApplyText(const Palette& p, Slots c) {
  c[ImGuiCol_Text] = p.text_primary;
  c[ImGuiCol_TextDisabled] = p.text_muted;
  c[ImGuiCol_TextLink] = p.accent;
  c[ImGuiCol_TextSelectedBg] = WithAlpha(p.accent, 0.35F);
  c[ImGuiCol_InputTextCursor] = p.text_primary;
}

void ApplySurfaces(const Palette& p, Slots c) {
  c[ImGuiCol_WindowBg] = p.bg_panel;
  c[ImGuiCol_ChildBg] = Clear(p);
  c[ImGuiCol_PopupBg] = p.bg_raised;
  c[ImGuiCol_MenuBarBg] = p.bg_panel;
  c[ImGuiCol_Border] = p.border_subtle;
  c[ImGuiCol_BorderShadow] = Clear(p);
  // Also the dock's tab bars: the app colour, so the selected tab alone joins its panel.
  c[ImGuiCol_TitleBg] = p.bg_app;
  c[ImGuiCol_TitleBgActive] = p.bg_app;
  c[ImGuiCol_TitleBgCollapsed] = p.bg_panel;
  c[ImGuiCol_ModalWindowDimBg] = WithAlpha(p.shadow, 0.5F);
  c[ImGuiCol_NavWindowingDimBg] = WithAlpha(p.shadow, 0.5F);
}

// Inputs sit sunken; buttons sit raised; selection is the translucent accent everywhere.
void ApplyControls(const Palette& p, Slots c) {
  c[ImGuiCol_FrameBg] = p.bg_sunken;
  c[ImGuiCol_FrameBgHovered] = p.bg_hover;
  c[ImGuiCol_FrameBgActive] = p.bg_hover;
  // The mark is drawn on a checked box, on any box hovered or held, on a radio button's frame
  // and, by the Controls panel, as its "modified" dot on the panel: the text colour stands out
  // on all of them, and a checked box takes the selection's shade.
  c[ImGuiCol_CheckMark] = p.text_primary;
  c[ImGuiCol_CheckboxSelectedBg] = p.bg_selected;
  // The value is printed across the grab, so the grab is a mid grey that the text stays
  // readable on, not the light accent.
  c[ImGuiCol_SliderGrab] = p.text_muted;
  c[ImGuiCol_SliderGrabActive] = p.text_secondary;
  c[ImGuiCol_Button] = p.bg_raised;
  c[ImGuiCol_ButtonHovered] = p.bg_hover;
  c[ImGuiCol_ButtonActive] = p.bg_selected;
  c[ImGuiCol_Header] = p.bg_selected;
  c[ImGuiCol_HeaderHovered] = p.bg_hover;
  c[ImGuiCol_HeaderActive] = p.bg_selected;
}

// Separators and grips stay quiet until the mouse finds them, then show the accent.
void ApplyEdges(const Palette& p, Slots c) {
  c[ImGuiCol_Separator] = p.border_subtle;
  c[ImGuiCol_SeparatorHovered] = p.accent;
  c[ImGuiCol_SeparatorActive] = p.accent;
  c[ImGuiCol_ResizeGrip] = Clear(p);
  c[ImGuiCol_ResizeGripHovered] = WithAlpha(p.accent, 0.6F);
  c[ImGuiCol_ResizeGripActive] = p.accent;
  c[ImGuiCol_ScrollbarBg] = Clear(p);
  c[ImGuiCol_ScrollbarGrab] = p.border_strong;
  c[ImGuiCol_ScrollbarGrabHovered] = p.text_muted;
  c[ImGuiCol_ScrollbarGrabActive] = p.text_secondary;
}

// The selected tab takes its panel's colour and joins the panel below; the others sit back in
// the app colour. No overline: a coloured strip over the tab is noise.
void ApplyTabs(const Palette& p, Slots c) {
  c[ImGuiCol_Tab] = p.bg_app;
  c[ImGuiCol_TabHovered] = p.bg_hover;
  c[ImGuiCol_TabSelected] = p.bg_panel;
  c[ImGuiCol_TabSelectedOverline] = Clear(p);
  c[ImGuiCol_TabDimmed] = p.bg_app;
  c[ImGuiCol_TabDimmedSelected] = p.bg_panel;
  c[ImGuiCol_TabDimmedSelectedOverline] = Clear(p);
  c[ImGuiCol_DockingPreview] = WithAlpha(p.accent, 0.3F);
  c[ImGuiCol_DockingEmptyBg] = p.bg_app;
}

void ApplyTables(const Palette& p, Slots c) {
  c[ImGuiCol_TableHeaderBg] = p.bg_raised;
  c[ImGuiCol_TableBorderStrong] = p.border_strong;
  c[ImGuiCol_TableBorderLight] = p.border_subtle;
  c[ImGuiCol_TableRowBg] = Clear(p);
  c[ImGuiCol_TableRowBgAlt] = WithAlpha(p.bg_hover, 0.35F);
  c[ImGuiCol_TreeLines] = p.border_subtle;
  c[ImGuiCol_PlotLines] = p.accent;
  c[ImGuiCol_PlotLinesHovered] = p.accent_hover;
  c[ImGuiCol_PlotHistogram] = p.accent;
  c[ImGuiCol_PlotHistogramHovered] = p.accent_hover;
}

void ApplyFocus(const Palette& p, Slots c) {
  c[ImGuiCol_DragDropTarget] = p.accent;
  c[ImGuiCol_DragDropTargetBg] = WithAlpha(p.accent, 0.12F);
  c[ImGuiCol_UnsavedMarker] = p.accent;
  c[ImGuiCol_NavCursor] = p.accent;
  c[ImGuiCol_NavWindowingHighlight] = p.accent;
}

}  // namespace

void ApplyColors(const Palette& palette, ImGuiStyle& style) {
  const Slots slots(style.Colors);
  ApplyText(palette, slots);
  ApplySurfaces(palette, slots);
  ApplyControls(palette, slots);
  ApplyEdges(palette, slots);
  ApplyTabs(palette, slots);
  ApplyTables(palette, slots);
  ApplyFocus(palette, slots);
}

}  // namespace dsb::app_ui
