// The canvas panel's toolbar: the zoom controls, the view toggles (rulers, grid, frame), the
// story controls and, at the right end, restart.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>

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
constexpr float kFitGap = 8.0F;  // between the zoom and the fit buttons
constexpr float kGroupGap = 12.0F;
constexpr int kToggles = 3;
// The zoom label's slot ("Fit · 100%"): a fixed width, so that zooming neither makes buttons come
// and go nor moves them.
constexpr float kZoomLabelWidth = 72.0F;

void PaintToolbarBackground(const Tokens& tokens, ImVec2 min, ImVec2 max) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(tokens.colors->bg_panel));
  list.AddLine(ImVec2(min.x, max.y - 1.0F), ImVec2(max.x, max.y - 1.0F),
               ToU32(tokens.colors->border_subtle));
}

void Gap(const Tokens& tokens, float pixels = kButtonGap) {
  ImGui::SameLine(0.0F, tokens.Px(pixels));
}

// `label` in a slot `width` wide, centred in it or at its start. The items after it keep their
// place whatever it says: when "Fit · 100%" became "125%", Zoom in and every button after it
// moved under the pointer, and a second click on Zoom in landed on Fit.
void LabelSlot(const Tokens& tokens, const std::string& label, float width, bool centred) {
  const float text = ImGui::CalcTextSize(label.c_str()).x;
  const float before = centred ? std::max((width - text) * 0.5F, 0.0F) : 0.0F;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() + before);
  ImGui::AlignTextToFramePadding();
  Text(tokens, label, TextTone::kSecondary);
  ImGui::SameLine(0.0F, 0.0F);
  ImGui::Dummy(ImVec2(std::max(width - before - text, 0.0F), 0.0F));
}

}  // namespace

std::string ZoomLabel(bool fit, float zoom) {
  const int percent = static_cast<int>(std::lround(zoom * 100.0F));
  return fit ? std::format("Fit · {}%", percent) : std::format("{}%", percent);
}

void CanvasPanel::DrawToolbar(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const ImVec2 min = ImGui::GetCursorScreenPos();
  // Taller than the design's when its buttons are, as with touch.
  const float height = std::max(tokens.Px(metrics::kCanvasToolbarHeight),
                                ImGui::GetFrameHeight() + tokens.Px(kToolbarInset));
  const ImVec2 max(min.x + ImGui::GetContentRegionAvail().x, min.y + height);
  PaintToolbarBackground(tokens, min, max);
  const float inset = (height - ImGui::GetFrameHeight()) * 0.5F;
  ImGui::SetCursorScreenPos(ImVec2(min.x + tokens.Px(kToolbarInset), min.y + inset));
  const ToolbarRoom room = RoomFor(tokens, max.x - min.x);
  DrawZoomControls(app, room);
  if (room.toggles > 0) {
    Gap(tokens, kGroupGap);
    DrawViewToggles(app, room.toggles);
  }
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

// What fits between the insets beside fit and restart, which are always there: the toggles from
// the left, then the zoom label, the actual-size button and the zoom buttons, each only when
// everything before it fits. A phone at twice the size has room for a toggle at most, and its
// restart button sat on the others. The story's pills check their own room.
CanvasPanel::ToolbarRoom CanvasPanel::RoomFor(const Tokens& tokens, float width) {
  const float button = ImGui::GetFrameHeight();
  const float gap = tokens.Px(kButtonGap);
  float used = tokens.Px((2.0F * kToolbarInset) + kGroupGap) + (2.0F * button);
  const auto take = [&used, width](float more) {
    used += more;
    return used <= width;
  };
  ToolbarRoom room{.zoom_buttons = false, .actual_size = false, .zoom_label = false, .toggles = 0};
  for (int toggle = 0; toggle < kToggles; ++toggle) {
    if (!take(button + (toggle == 0 ? tokens.Px(kGroupGap) : gap))) {
      return room;
    }
    room.toggles = toggle + 1;
  }
  room.zoom_label = take(tokens.Px(kZoomLabelWidth + kFitGap));
  room.actual_size = room.zoom_label && take(gap + button);
  room.zoom_buttons = room.actual_size && take(2.0F * (button + gap));
  return room;
}

void CanvasPanel::DrawZoomControls(const AppContext& app, ToolbarRoom room) const {
  const Tokens& tokens = *app.tokens;
  AppState& state = *app.state;
  if (room.zoom_buttons) {
    if (IconButton(tokens, "##zoom-out", icons::kZoomOut,
                   {.tooltip = "Zoom out", .keys = FormatChord(shortcut::kZoomOut)})) {
      ZoomOut(state);
    }
    Gap(tokens);
  }
  if (room.zoom_label) {
    LabelSlot(tokens, ZoomLabel(state.canvas.fit, shown_zoom_), tokens.Px(kZoomLabelWidth),
              room.zoom_buttons);
  }
  if (room.zoom_buttons) {
    Gap(tokens);
    if (IconButton(tokens, "##zoom-in", icons::kZoomIn,
                   {.tooltip = "Zoom in", .keys = FormatChord(shortcut::kZoomIn)})) {
      ZoomIn(state);
    }
  }
  if (room.zoom_label) {
    Gap(tokens, kFitGap);
  }
  if (IconButton(tokens, "##fit", icons::kMaximize,
                 {.selected = state.canvas.fit,
                  .tooltip = "Fit to canvas",
                  .keys = FormatChord(shortcut::kZoomFit)})) {
    Fit(state);
  }
  if (room.actual_size) {
    Gap(tokens);
    if (IconButton(tokens, "##actual", icons::kRatio,
                   {.tooltip = "Actual size", .keys = FormatChord(shortcut::kZoomActualSize)})) {
      ActualSize(state);
    }
  }
}

void CanvasPanel::DrawViewToggles(const AppContext& app, int count) {
  const Tokens& tokens = *app.tokens;
  CanvasOptions& canvas = app.state->canvas;
  struct Toggle {
    const char* id;
    char32_t icon;
    bool* on;
    std::string_view tooltip;
    std::string keys;
  };
  const std::array<Toggle, kToggles> toggles{{
      {"##rulers", icons::kRuler, &canvas.rulers, "Rulers", FormatChord(shortcut::kToggleRulers)},
      {"##grid", icons::kGrid3X3, &canvas.grid, "Grid", FormatChord(shortcut::kToggleGrid)},
      {"##frame", icons::kSquareDashed, &canvas.frame, "Frame", ""},
  }};
  for (int index = 0; index < count; ++index) {
    const Toggle& toggle = toggles.at(static_cast<std::size_t>(index));
    if (index > 0) {
      Gap(tokens);
    }
    if (IconButton(tokens, toggle.id, toggle.icon,
                   {.selected = *toggle.on, .tooltip = toggle.tooltip, .keys = toggle.keys})) {
      *toggle.on = !*toggle.on;
    }
  }
}

}  // namespace dsb::app_ui
