#include "panels/canvas_panel.h"

#include <cmath>
#include <format>
#include <utility>

#include <imgui.h>

#include "panels/canvas_messages.h"
#include "panels/canvas_overlays.h"
#include "panels/canvas_paint.h"

namespace dsb::app_ui {
namespace {

constexpr ImGuiButtonFlags kCanvasButtons =
    ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle;

std::string Capitalized(std::string_view word) {
  std::string text(word);
  if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') {
    text[0] = static_cast<char>(text[0] - 'a' + 'A');
  }
  return text;
}

}  // namespace

std::string CanvasCaption(const Viewport& viewport, ImVec2 image) {
  const auto width = static_cast<int>(std::lround(image.x));
  const auto height = static_cast<int>(std::lround(image.y));
  if (viewport.IsAuto()) {
    return std::format("auto · {} x {}", width, height);
  }
  std::string caption = std::format("{} x {}", viewport.width, viewport.height);
  if (!viewport.preset.empty()) {
    caption += " · " + Capitalized(viewport.preset);
  }
  return caption;
}

void CanvasPanel::Draw(AppContext& app) {
  pending_ = {};
  DrawToolbar(app);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const CanvasArea area{.min = min, .max = ImVec2(min.x + avail.x, min.y + avail.y)};
  PaintSurround(*ImGui::GetWindowDrawList(), *app.tokens, area);
  if (app.story->Session() == nullptr) {
    app.state->canvas_has_input = false;
    DrawNoStory(app);
    return;
  }
  DrawStory(app, area);
}

void CanvasPanel::DrawStory(AppContext& app, const CanvasArea& area) {
  const Tokens& tokens = *app.tokens;
  const CanvasTexture& texture = app.story->Texture();
  ImGui::InvisibleButton("##canvas", area.Size(), kCanvasButtons);
  if (texture.Empty()) {
    // Failed before its first picture, or the first frame of an auto-sized story, which
    // measures itself.
    if (app.story->Failure()) {
      DrawFailure(app, area);
    }
    return;
  }
  const ImVec2 picture = app.story->PictureSize();
  const bool rulers = app.state->canvas.rulers;
  const CanvasArea inside = rulers ? InsideRulers(area, tokens) : area;
  const CanvasLayout layout =
      LayoutCanvas(inside, picture, app.state->canvas, tokens.Px(kFitMargin));
  shown_zoom_ = layout.transform.zoom;
  Interact(app, inside, layout);

  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.PushClipRect(area.min, area.max, true);
  const bool focused = app.state->canvas_has_input;
  PaintStory(list, tokens, texture, layout,
             {.focused = focused,
              .frame = app.state->canvas.frame,
              .checkerboard = app.story->Params().background == "transparent"});
  if (app.state->canvas.grid) {
    PaintGrid(list, tokens, layout);
  }
  PaintCaption(list, tokens, layout,
               CanvasCaption(app.story->Session()->CurrentMode().viewport, picture), focused);
  if (rulers) {
    PaintRulers(list, tokens, area, layout);
  }
  list.PopClipRect();
  if (app.story->Failure()) {
    DrawFailure(app, area);
  }
}

void CanvasPanel::Interact(AppContext& app, const CanvasArea& area, const CanvasLayout& layout) {
  const ImGuiIO& io = ImGui::GetIO();
  CanvasOptions& options = app.state->canvas;
  bool& focused = app.state->canvas_has_input;
  const bool hovered = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
    focused = layout.Contains(io.MousePos);
  }
  if (focused && (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || !ImGui::IsWindowFocused())) {
    focused = false;
  }
  if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0F)) {
    if (options.fit) {
      options = CanvasOptions{.zoom = shown_zoom_,
                              .fit = false,
                              .rulers = options.rulers,
                              .grid = options.grid,
                              .frame = options.frame,
                              .pan = {},
                              .background = options.background};
    }
    options.pan = ImVec2(options.pan.x + io.MouseDelta.x, options.pan.y + io.MouseDelta.y);
  }
  if (hovered && !focused && io.KeyCtrl && io.MouseWheel != 0.0F) {
    const float zoom =
        io.MouseWheel > 0.0F ? app_ui::ZoomIn(shown_zoom_) : app_ui::ZoomOut(shown_zoom_);
    ZoomAt(options, area, layout, io.MousePos, zoom);
  }
  pending_ = input_.Collect(layout.transform, hovered && layout.Contains(io.MousePos), focused);
  // The next frame is drawn at the density this zoom shows it at, so it stays sharp.
  pending_.pixel_density = StoryPixelDensity(layout.transform.zoom, io.DisplayFramebufferScale.x,
                                             app.story->PictureSize());
}

harness::FrameInput CanvasPanel::TakeInput() {
  return std::exchange(pending_, harness::FrameInput{});
}

void CanvasPanel::ZoomIn(AppState& state) const {
  state.canvas.zoom = app_ui::ZoomIn(shown_zoom_);
  if (state.canvas.fit) {
    state.canvas.pan = {};
  }
  state.canvas.fit = false;
}

void CanvasPanel::ZoomOut(AppState& state) const {
  state.canvas.zoom = app_ui::ZoomOut(shown_zoom_);
  if (state.canvas.fit) {
    state.canvas.pan = {};
  }
  state.canvas.fit = false;
}

void CanvasPanel::ActualSize(AppState& state) {
  state.canvas.zoom = 1.0F;
  state.canvas.pan = {};
  state.canvas.fit = false;
}

void CanvasPanel::Fit(AppState& state) {
  state.canvas.fit = true;
  state.canvas.pan = {};
}

}  // namespace dsb::app_ui
