#include "theme/apply_theme.h"

namespace dsb::app_ui {

void ApplyTheme(const Tokens& tokens, ImGuiStyle& style) {
  style = ImGuiStyle();
  ApplyMetrics(style, tokens.touch);
  ApplyColors(*tokens.colors, style);
  style.ScaleAllSizes(tokens.scale);
  style.FontScaleDpi = tokens.scale;
}

namespace {

constexpr float kTouchItemSpacing = 8.0F;
constexpr float kTouchScrollbar = 4.0F;
// Dear ImGui insets a scrollbar's grab by the padding on every side: the desktop's 2 px would
// leave a 4 px bar no grab at all.
constexpr float kTouchScrollbarPadding = 1.0F;
constexpr float kTouchGrab = 20.0F;

void ApplyTouchMetrics(ImGuiStyle& style) {
  style.FramePadding.y = (metrics::kTouchTarget - type_size::kBody) * 0.5F;
  style.ItemSpacing.y = kTouchItemSpacing;
  style.ScrollbarSize = kTouchScrollbar;
  style.ScrollbarPadding = kTouchScrollbarPadding;
  style.GrabMinSize = kTouchGrab;
}

}  // namespace

void ApplyMetrics(ImGuiStyle& style, bool touch) {
  style.FontSizeBase = type_size::kBody;
  style.WindowPadding = ImVec2(metrics::kWindowPadding, metrics::kWindowPadding);
  style.FramePadding = metrics::kFramePadding;
  style.ItemSpacing = metrics::kItemSpacing;
  style.ItemInnerSpacing = ImVec2(6.0F, 4.0F);
  style.CellPadding = ImVec2(8.0F, 4.0F);
  style.IndentSpacing = metrics::kIndent;
  style.ScrollbarSize = 10.0F;
  style.ScrollbarPadding = 2.0F;
  style.GrabMinSize = 10.0F;

  // No window borders: panels are separated by the 1 px gaps of the dock and their own
  // background; popups keep a strong border so they stand off the content below.
  style.WindowBorderSize = 0.0F;
  style.ChildBorderSize = 1.0F;
  style.PopupBorderSize = 1.0F;
  style.FrameBorderSize = 0.0F;
  style.TabBorderSize = 0.0F;
  style.TabBarBorderSize = 1.0F;
  style.TabBarOverlineSize = 0.0F;  // no coloured strip over the selected tab

  style.WindowRounding = metrics::kRadiusPanel;
  style.ChildRounding = metrics::kRadiusPanel;
  style.PopupRounding = metrics::kRadiusPanel;
  style.FrameRounding = metrics::kRadiusControl;
  style.GrabRounding = metrics::kRadiusControl;
  style.ScrollbarRounding = metrics::kRadiusPill;
  style.TabRounding = metrics::kRadiusControl;
  style.SelectableRounding = metrics::kRadiusControl;
  style.ImageRounding = 0.0F;

  style.WindowTitleAlign = ImVec2(0.0F, 0.5F);
  style.WindowMenuButtonPosition = ImGuiDir_None;  // the dock's tab bars need no window menu
  style.TabCloseButtonMinWidthUnselected = -1.0F;  // panels cannot be closed from their tabs
  style.TabCloseButtonMinWidthSelected = -1.0F;
  style.DisabledAlpha = 0.45F;
  if (touch) {
    ApplyTouchMetrics(style);
  }
}

}  // namespace dsb::app_ui
