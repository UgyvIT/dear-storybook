// The canvas panel's toolbar: the zoom controls, the view toggles (rulers, grid, frame), the
// story controls and, at the right end, restart.

#include <format>
#include <string>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "panels/canvas_panel.h"
#include "shortcuts.h"
#include "theme/color.h"
#include "widgets/button.h"
#include "widgets/icon_button.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kToolbarInset = 8.0F;
constexpr float kButtonGap = 2.0F;
constexpr float kGroupGap = 12.0F;

void PaintToolbarBackground(const Tokens& tokens, ImVec2 min, ImVec2 max) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(tokens.colors->bg_panel));
  list.AddLine(ImVec2(min.x, max.y - 1.0F), ImVec2(max.x, max.y - 1.0F),
               ToU32(tokens.colors->border_subtle));
}

void Gap(const Tokens& tokens, float pixels = kButtonGap) {
  ImGui::SameLine(0.0F, tokens.Px(pixels));
}

}  // namespace

std::string ZoomLabel(bool fit, float zoom) {
  const int percent = static_cast<int>(std::lround(zoom * 100.0F));
  return fit ? std::format("Fit · {}%", percent) : std::format("{}%", percent);
}

void CanvasPanel::DrawToolbar(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float height = tokens.Px(metrics::kCanvasToolbarHeight);
  const ImVec2 max(min.x + ImGui::GetContentRegionAvail().x, min.y + height);
  PaintToolbarBackground(tokens, min, max);
  const float inset = (height - ImGui::GetFrameHeight()) * 0.5F;
  ImGui::SetCursorScreenPos(ImVec2(min.x + tokens.Px(kToolbarInset), min.y + inset));
  DrawZoomControls(app);
  Gap(tokens, kGroupGap);
  DrawViewToggles(app);
  Gap(tokens, kGroupGap);
  const float button = ImGui::GetFrameHeight();
  DrawStoryControls(app, max.x - tokens.Px(kToolbarInset + kGroupGap) - button);

  ImGui::SameLine();
  ImGui::SetCursorScreenPos(ImVec2(max.x - tokens.Px(kToolbarInset) - button, min.y + inset));
  const DisabledScope disabled(app.story->Session() == nullptr);
  if (IconButton(tokens, "##restart", icons::kRotateCw,
                 {.tooltip = "Restart story", .keys = FormatChord(shortcut::kRestartStory)})) {
    app.story->Restart();
  }
  ImGui::SetCursorScreenPos(ImVec2(min.x, max.y));
}

void CanvasPanel::DrawZoomControls(const AppContext& app) const {
  const Tokens& tokens = *app.tokens;
  AppState& state = *app.state;
  if (IconButton(tokens, "##zoom-out", icons::kZoomOut,
                 {.tooltip = "Zoom out", .keys = FormatChord(shortcut::kZoomOut)})) {
    ZoomOut(state);
  }
  Gap(tokens);
  ImGui::AlignTextToFramePadding();
  Text(tokens, ZoomLabel(state.canvas.fit, shown_zoom_), TextTone::kSecondary);
  Gap(tokens);
  if (IconButton(tokens, "##zoom-in", icons::kZoomIn,
                 {.tooltip = "Zoom in", .keys = FormatChord(shortcut::kZoomIn)})) {
    ZoomIn(state);
  }
  Gap(tokens, 8.0F);
  if (IconButton(tokens, "##fit", icons::kMaximize,
                 {.selected = state.canvas.fit,
                  .tooltip = "Fit to canvas",
                  .keys = FormatChord(shortcut::kZoomFit)})) {
    Fit(state);
  }
  Gap(tokens);
  if (IconButton(tokens, "##actual", icons::kRatio,
                 {.tooltip = "Actual size", .keys = FormatChord(shortcut::kZoomActualSize)})) {
    ActualSize(state);
  }
}

void CanvasPanel::DrawViewToggles(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  CanvasOptions& canvas = app.state->canvas;
  if (IconButton(tokens, "##rulers", icons::kRuler,
                 {.selected = canvas.rulers,
                  .tooltip = "Rulers",
                  .keys = FormatChord(shortcut::kToggleRulers)})) {
    canvas.rulers = !canvas.rulers;
  }
  Gap(tokens);
  if (IconButton(tokens, "##grid", icons::kGrid3X3,
                 {.selected = canvas.grid,
                  .tooltip = "Grid",
                  .keys = FormatChord(shortcut::kToggleGrid)})) {
    canvas.grid = !canvas.grid;
  }
  Gap(tokens);
  if (IconButton(tokens, "##frame", icons::kSquareDashed,
                 {.selected = canvas.frame, .tooltip = "Frame"})) {
    canvas.frame = !canvas.frame;
  }
}

}  // namespace dsb::app_ui
