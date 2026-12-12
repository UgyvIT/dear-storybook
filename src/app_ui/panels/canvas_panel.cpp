#include "panels/canvas_panel.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/controls/touch_claim.h"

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

// The story pixel under `point` and its colour in the picture the canvas shows.
std::optional<CanvasProbe> Probe(StoryHost& story, const CanvasLayout& layout, ImVec2 point) {
  const ImVec2 picture = story.PictureSize();
  const std::optional<StoryPixel> pixel = StoryPixelAt(layout, picture, point);
  if (!pixel || story.Session() == nullptr) {
    return std::nullopt;
  }
  const Image& capture = story.Session()->Capture();
  // The capture may be denser than the picture (see StoryPixelDensity).
  const float density = static_cast<float>(capture.Width()) / picture.x;
  const int x =
      std::min(static_cast<int>(static_cast<float>(pixel->x) * density), capture.Width() - 1);
  const int y =
      std::min(static_cast<int>(static_cast<float>(pixel->y) * density), capture.Height() - 1);
  if (capture.Empty() || x < 0 || y < 0) {
    return std::nullopt;
  }
  return CanvasProbe{.x = pixel->x, .y = pixel->y, .color = capture.At(x, y)};
}

bool Inside(const CanvasArea& area, ImVec2 point) {
  return point.x >= area.min.x && point.y >= area.min.y && point.x < area.max.x
         && point.y < area.max.y;
}

// Shows the story at `zoom`; from the fit, centred as the fit showed it.
void ZoomTo(CanvasOptions& canvas, float zoom) {
  canvas.zoom = zoom;
  if (canvas.fit) {
    canvas.pan = {};
  }
  canvas.fit = false;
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
  DrawBody(app);
  story_has_keys_ = app.state->canvas_has_input;
}

void CanvasPanel::DrawBody(AppContext& app) {
  pending_ = {};
  app.state->probe.reset();  // set again while the pointer is over the story
  DrawToolbar(app);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const CanvasArea area{.min = min, .max = ImVec2(min.x + avail.x, min.y + avail.y)};
  PaintSurround(*ImGui::GetWindowDrawList(), *app.tokens, area);
  // A story that failed, or did not open, steps no more and takes no keys: the workbench's
  // shortcuts, Restart story among them, work again.
  if (app.story->Session() == nullptr || app.story->Failure()) {
    app.state->canvas_has_input = false;
  }
  if (app.story->Session() == nullptr) {
    if (app.story->Failure()) {
      DrawFailure(app, area);  // the story did not open
    } else {
      DrawNoStory(app);
    }
    return;
  }
  DrawStory(app, area);
}

void CanvasPanel::DrawStory(AppContext& app, const CanvasArea& area) {
  const Tokens& tokens = *app.tokens;
  const CanvasTexture& texture = app.story->Texture();
  ImGui::InvisibleButton("##canvas", area.Size(), kCanvasButtons);
  controls::ClaimTouchDrag();  // one finger on the story is the story's input, as the mouse is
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
  const CanvasLayout layout = LayOut(app, inside, picture);
  shown_zoom_ = layout.transform.zoom;
  Interact(app, inside, layout);
  HoldPicture(app, picture);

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

CanvasLayout CanvasPanel::LayOut(const AppContext& app, const CanvasArea& area,
                                 ImVec2 picture) const {
  const bool held = held_.has_value() && held_->generation == app.story->Generation();
  CanvasLayout layout = LayoutCanvas(area, held ? held_->size : picture, app.state->canvas,
                                     app.tokens->Px(kFitMargin));
  layout.size = ImVec2(picture.x * layout.transform.zoom, picture.y * layout.transform.zoom);
  return layout;
}

void CanvasPanel::HoldPicture(const AppContext& app, ImVec2 picture) {
  // The probe is the pointer on the story.
  if (!app.state->canvas_has_input && !app.state->probe.has_value()) {
    held_.reset();
  } else if (!held_ || held_->generation != app.story->Generation()) {
    held_ = HeldPicture{.size = picture, .generation = app.story->Generation()};
  }
}

void CanvasPanel::Interact(AppContext& app, const CanvasArea& area, const CanvasLayout& layout) {
  const ImGuiIO& io = ImGui::GetIO();
  bool& focused = app.state->canvas_has_input;
  const bool hovered = ImGui::IsItemHovered();
  if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
    focused = layout.Contains(io.MousePos) && !app.story->Failure();
  }
  if (focused && (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || !ImGui::IsWindowFocused())) {
    focused = false;
  }
  Navigate(*app.state, area, layout, hovered);
  app.state->probe = hovered ? Probe(*app.story, layout, io.MousePos) : std::nullopt;
  app.state->over_story = hovered && layout.Contains(io.MousePos);
  pending_ = input_.Collect(layout.transform, app.state->over_story, focused);
  collected_ = true;
  // The next frame is drawn at the density this zoom shows it at, so it stays sharp.
  pending_.pixel_density = StoryPixelDensity(layout.transform.zoom, io.DisplayFramebufferScale.x,
                                             app.story->PictureSize());
}

void CanvasPanel::Navigate(AppState& state, const CanvasArea& area, const CanvasLayout& layout,
                           bool hovered) const {
  const ImGuiIO& io = ImGui::GetIO();
  CanvasOptions& options = state.canvas;
  // The middle button pans anywhere; the left one, or a finger, beside the story.
  const bool beside = !layout.Contains(io.MouseClickedPos[ImGuiMouseButton_Left]);
  if (ImGui::IsItemActive()
      && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0F)
          || (beside && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0F)))) {
    Pan(options, io.MouseDelta);
  }
  if (hovered && !state.canvas_has_input && io.KeyCtrl && io.MouseWheel != 0.0F) {
    const float zoom =
        io.MouseWheel > 0.0F ? app_ui::ZoomIn(shown_zoom_) : app_ui::ZoomOut(shown_zoom_);
    ZoomAt(options, area, layout, io.MousePos, zoom);
  }
  // Two fingers that began on the canvas zoom around their centre and carry the story along.
  if (const std::optional<PinchStep>& pinch = state.pinch; pinch && Inside(area, pinch->start)) {
    state.canvas_has_input = false;  // the first finger's press was for the view, not the story
    ZoomAt(options, area, layout, pinch->from, shown_zoom_ * pinch->scale);
    Pan(options, ImVec2(pinch->to.x - pinch->from.x, pinch->to.y - pinch->from.y));
  }
  // A double click or tap beside the story fits it, or shows it at its real size.
  if (hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && beside) {
    if (options.fit) {
      ActualSize(state);
    } else {
      Fit(state);
    }
  }
}

void CanvasPanel::Pan(CanvasOptions& options, ImVec2 by) const {
  if (by.x == 0.0F && by.y == 0.0F) {
    return;  // held still: a click, which must not undo the fit
  }
  if (options.fit) {
    // Fitted, the story has no pan of its own: it moves from where the fit shows it.
    options.fit = false;
    options.zoom = shown_zoom_;
    options.pan = {};
  }
  options.pan = ImVec2(options.pan.x + by.x, options.pan.y + by.y);
}

namespace {
// What browsers call a user activation, in the workbench's frame: a click let go, Enter or Space,
// or a copy or cut chord of a text field (Ctrl+C, Ctrl+X, Ctrl+Insert, Shift+Delete). A story's
// copy reaches the platform's clipboard only in such a frame, so a story copies when the user
// asks it to (a chord, its own Copy button) and never by itself.
bool UserActivation() {
  const ImGuiIO& io = ImGui::GetIO();
  const auto pressed = [](ImGuiKey key) { return ImGui::IsKeyPressed(key, false); };
  return ImGui::IsMouseReleased(ImGuiMouseButton_Left) || pressed(ImGuiKey_Enter)
         || pressed(ImGuiKey_KeypadEnter) || pressed(ImGuiKey_Space)
         || (io.KeyCtrl && (pressed(ImGuiKey_C) || pressed(ImGuiKey_X) || pressed(ImGuiKey_Insert)))
         || (io.KeyShift && pressed(ImGuiKey_Delete));
}
}  // namespace

ImGuiMouseCursor ShowableCursor(ImGuiMouseCursor cursor) noexcept {
  return cursor >= ImGuiMouseCursor_None && cursor < ImGuiMouseCursor_COUNT
             ? cursor
             : ImGuiMouseCursor_Arrow;
}

void CanvasPanel::ApplyStoryRequests(const AppContext& app) {
  const harness::StorySession* session = app.story->Session();
  if (session == nullptr || app.story->Failure()) {
    return;
  }
  if (app.state->over_story) {
    ImGui::SetMouseCursor(ShowableCursor(session->RequestedCursor()));
  }
  if (!app.state->canvas_has_input) {
    return;
  }
  if (const char* text = session->CopiedText(); text != nullptr && UserActivation()) {
    ImGui::SetClipboardText(text);
  }
  if (session->WantsTextInput()) {
    ImGui::GetCurrentContext()->PlatformImeData.WantTextInput = true;
  }
}

harness::FrameInput CanvasPanel::TakeInput() {
  if (!std::exchange(collected_, false)) {
    input_.ReleaseKeys(pending_.keys);  // a key held when the canvas went out of sight
  }
  return std::exchange(pending_, harness::FrameInput{});
}

void CanvasPanel::ZoomIn(AppState& state) const {
  ZoomTo(state.canvas, app_ui::ZoomIn(shown_zoom_));
}

void CanvasPanel::ZoomOut(AppState& state) const {
  ZoomTo(state.canvas, app_ui::ZoomOut(shown_zoom_));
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
