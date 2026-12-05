// Maps a Theme onto Dear ImGui's style, so the stock widgets a story or an application mixes
// with demo::ui components (tooltips, popups, inputs, sliders) share their look.

#include <cmath>
#include <cstddef>
#include <span>

#include "demo/ui/Theme.h"
#include "demo/ui/Tokens.h"

namespace demo::ui {
namespace {

using Colors = std::span<ImVec4, static_cast<std::size_t>(ImGuiCol_COUNT)>;

ImVec4 Vec(ImU32 color, float alpha = 1.0F) {
  ImVec4 vec = ImGui::ColorConvertU32ToFloat4(color);
  vec.w = alpha;
  return vec;
}

void ApplySurfaces(const Palette& p, Colors c) {
  c[ImGuiCol_Text] = Vec(p.text);
  c[ImGuiCol_TextDisabled] = Vec(p.textMuted);
  c[ImGuiCol_WindowBg] = Vec(p.surface);
  c[ImGuiCol_ChildBg] = Vec(p.surface, 0.0F);
  c[ImGuiCol_PopupBg] = Vec(p.raised);
  c[ImGuiCol_Border] = Vec(p.borderStrong);
  c[ImGuiCol_BorderShadow] = Vec(p.surface, 0.0F);
  c[ImGuiCol_TitleBg] = Vec(p.raised);
  c[ImGuiCol_TitleBgActive] = Vec(p.raised);
  c[ImGuiCol_TitleBgCollapsed] = Vec(p.raised);
  c[ImGuiCol_MenuBarBg] = Vec(p.raised);
  c[ImGuiCol_ScrollbarBg] = Vec(p.surface, 0.0F);
  c[ImGuiCol_ScrollbarGrab] = Vec(p.borderStrong);
  c[ImGuiCol_ScrollbarGrabHovered] = Vec(p.textMuted);
  c[ImGuiCol_ScrollbarGrabActive] = Vec(p.textSecondary);
  c[ImGuiCol_Separator] = Vec(p.border);
  c[ImGuiCol_TableHeaderBg] = Vec(p.control);
  c[ImGuiCol_TableBorderStrong] = Vec(p.borderStrong);
  c[ImGuiCol_TableBorderLight] = Vec(p.border);
  c[ImGuiCol_TableRowBg] = Vec(p.surface, 0.0F);
  c[ImGuiCol_TableRowBgAlt] = Vec(p.subtleHovered);
  c[ImGuiCol_TreeLines] = Vec(p.borderStrong);
  c[ImGuiCol_DockingEmptyBg] = Vec(p.surface);
  c[ImGuiCol_UnsavedMarker] = Vec(p.text);
  c[ImGuiCol_NavWindowingHighlight] = Vec(p.text, 0.7F);
  c[ImGuiCol_NavWindowingDimBg] = Vec(p.sunken, 0.2F);
  c[ImGuiCol_ModalWindowDimBg] = Vec(p.sunken, 0.6F);
}

void ApplyControls(const Palette& p, Colors c) {
  c[ImGuiCol_FrameBg] = Vec(p.sunken);
  c[ImGuiCol_FrameBgHovered] = Vec(p.subtleHovered);
  c[ImGuiCol_FrameBgActive] = Vec(p.subtleActive);
  c[ImGuiCol_Button] = Vec(p.control);
  c[ImGuiCol_ButtonHovered] = Vec(p.controlHovered);
  c[ImGuiCol_ButtonActive] = Vec(p.controlActive);
  c[ImGuiCol_Header] = Vec(p.controlHovered);
  c[ImGuiCol_HeaderHovered] = Vec(p.controlHovered);
  c[ImGuiCol_HeaderActive] = Vec(p.controlActive);
  c[ImGuiCol_Tab] = Vec(p.control);
  c[ImGuiCol_TabHovered] = Vec(p.controlHovered);
  c[ImGuiCol_TabSelected] = Vec(p.controlActive);
  c[ImGuiCol_TabDimmed] = Vec(p.control);
  c[ImGuiCol_TabDimmedSelected] = Vec(p.controlActive);
  // The selected tab stands out by its fill alone: no coloured strip across its top.
  c[ImGuiCol_TabSelectedOverline] = Vec(p.text, 0.0F);
  c[ImGuiCol_TabDimmedSelectedOverline] = Vec(p.text, 0.0F);
}

void ApplyAccent(const AccentColors& a, Colors c) {
  c[ImGuiCol_CheckMark] = Vec(a.text);
  c[ImGuiCol_CheckboxSelectedBg] = Vec(a.fill, 0.18F);
  c[ImGuiCol_SliderGrab] = Vec(a.fill);
  c[ImGuiCol_SliderGrabActive] = Vec(a.fillActive);
  c[ImGuiCol_PlotLines] = Vec(a.text);
  c[ImGuiCol_PlotLinesHovered] = Vec(a.fillHovered);
  c[ImGuiCol_PlotHistogram] = Vec(a.fill);
  c[ImGuiCol_PlotHistogramHovered] = Vec(a.fillHovered);
  c[ImGuiCol_TextLink] = Vec(a.text);
  c[ImGuiCol_TextSelectedBg] = Vec(a.fill, 0.35F);
  c[ImGuiCol_InputTextCursor] = Vec(a.text);
  c[ImGuiCol_SeparatorHovered] = Vec(a.text, 0.6F);
  c[ImGuiCol_SeparatorActive] = Vec(a.text);
  c[ImGuiCol_ResizeGrip] = Vec(a.text, 0.0F);
  c[ImGuiCol_ResizeGripHovered] = Vec(a.text, 0.5F);
  c[ImGuiCol_ResizeGripActive] = Vec(a.text, 0.8F);
  c[ImGuiCol_DockingPreview] = Vec(a.text, 0.7F);
  c[ImGuiCol_DragDropTarget] = Vec(a.focusRing);
  c[ImGuiCol_DragDropTargetBg] = Vec(a.fill, 0.1F);
  c[ImGuiCol_NavCursor] = Vec(a.focusRing);
}

void ApplySizes(const Theme& theme, ImGuiStyle& style) {
  const Metrics& m = theme.metrics;
  const ControlMetrics& medium = m.ForSize(Size::Medium);
  const float scale = theme.options.scale;
  const float font_size = tokens::kFontSizeBody * scale;
  // Stock frames (inputs, combos) get the height of a medium demo::ui control.
  const float frame_padding_y = std::floor((medium.height - font_size) * 0.5F);
  style.WindowPadding = ImVec2(m.padding, m.padding);
  style.FramePadding = ImVec2(std::round(medium.paddingX * 0.75F), frame_padding_y);
  style.ItemSpacing = ImVec2(m.spacing, m.spacing);
  style.ItemInnerSpacing = ImVec2(std::round(m.spacing * 0.75F), std::round(m.spacing * 0.5F));
  style.CellPadding = ImVec2(m.spacing, std::round(m.spacing * 0.5F));
  style.IndentSpacing = std::round(tokens::kSpaceLg * scale);
  style.ScrollbarSize = std::round(tokens::kSpaceMd * scale);
  style.GrabMinSize = std::round(tokens::kSpaceMd * scale);
  style.WindowRounding = m.ForSize(Size::Large).rounding;
  style.PopupRounding = m.ForSize(Size::Large).rounding;
  style.ChildRounding = medium.rounding;
  style.FrameRounding = medium.rounding;
  style.GrabRounding = m.ForSize(Size::Small).rounding;
  style.TabRounding = medium.rounding;
  style.ScrollbarRounding = medium.rounding;
  style.WindowBorderSize = 0.0F;
  style.ChildBorderSize = m.borderWidth;
  style.PopupBorderSize = m.borderWidth;
  style.FrameBorderSize = theme.options.scheme == ColorScheme::HighContrast ? m.borderWidth : 0.0F;
  style.TabBorderSize = 0.0F;
  style.TabBarOverlineSize = 0.0F;
  style.DisabledAlpha = tokens::kDisabledAlpha;
  style.FontSizeBase = tokens::kFontSizeBody;
  style.FontScaleMain = scale;
}

}  // namespace

void ApplyImGuiStyle(const Theme& theme, ImGuiStyle& style) {
  const Colors colors(style.Colors);
  ApplySurfaces(theme.colors, colors);
  ApplyControls(theme.colors, colors);
  ApplyAccent(theme.colors.accent, colors);
  ApplySizes(theme, style);
}

}  // namespace demo::ui
