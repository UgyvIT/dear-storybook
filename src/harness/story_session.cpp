#include "dsb/harness/story_session.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <memory>
#include <utility>
#include <vector>

#include <imgui.h>

#include "dsb/describe/json_codec.h"
#include "dsb/harness/default_host_adapter.h"
#include "dsb/image/ops.h"

#include "background.h"
#include "canvas_layout.h"
#include "capture_key.h"
#include "capture_region.h"
#include "ctx_sink.h"
#include "frame_driver.h"
#include "imgui_assert_trap.h"
#include "story_context.h"

namespace dsb::harness {
namespace {

// The time step of the settling frame: long enough for any UI animation to finish.
constexpr float kSettleDeltaTime = 10.0F;

}  // namespace

class StorySession::Impl {
 public:
  Impl(const StoryEntry& story, const SessionConfig& config, std::unique_ptr<HostAdapter> owned,
       HostAdapter& adapter, std::unique_ptr<ArgsInstance> args)
      : config_(config),
        owned_adapter_(std::move(owned)),
        adapter_(&adapter),
        args_(std::move(args)),
        layout_(ResolveCanvasLayout(config, story.decorators)) {
    Restart();
  }

  [[nodiscard]] ArgsInstance& Args() noexcept { return *args_; }

  [[nodiscard]] Expected<void> ApplyArgsJson(const Json& partial, describe::ReadOnly read_only) {
    describe::FieldTree tree = args_->Reflect();
    return describe::ApplyJson(tree, partial, args_->Buffers(), read_only);
  }

  void Restart() {
    context_.reset();
    state_ = CtxState{.mode = config_.mode, .forced = config_.forced};
    rng_ = Random(config_.seed);
    forced_.Reset();
    logs_.Clear();
    actions_.Clear();
    DropFrame();
    ForgetCapture();
  }

  [[nodiscard]] Expected<FrameMetrics> Frame(const FrameInput& input);

  [[nodiscard]] Expected<std::vector<FrameMetrics>> Settle(const RenderOptions& options) {
    const int frames = std::max(options.warmup_frames, 2) + forced_.ExtraSettleFrames();
    const int settle = std::max(frames - 3, forced_.ExtraSettleFrames());  // after a forced press
    std::vector<FrameMetrics> metrics;
    metrics.reserve(static_cast<std::size_t>(frames));
    for (int i = 0; i < frames; ++i) {
      const bool settling = options.settle_animations && i == settle;
      Expected<FrameMetrics> frame =
          Frame({.delta_time = settling ? kSettleDeltaTime : options.delta_time});
      if (!frame) {
        return Unexpected(std::move(frame).error());
      }
      metrics.push_back(*frame);
    }
    return metrics;
  }

  [[nodiscard]] const Image& Capture() {
    if (!captured_) {
      captured_ = true;
      showing_ = Recapture();
    }
    return showing_ ? capture_ : no_target_;
  }

  [[nodiscard]] std::uint64_t CaptureVersion() const noexcept {
    return showing_ ? capture_version_ : 0;
  }
  [[nodiscard]] const render::RenderStats& CaptureStats() const noexcept { return capture_stats_; }
  [[nodiscard]] Rect ContentRect() const noexcept { return content_; }
  [[nodiscard]] Rect Canvas() const noexcept {
    return {.x = 0, .y = 0, .width = layout_.width, .height = layout_.height};
  }
  [[nodiscard]] const ActionLog& Actions() const noexcept { return actions_; }
  [[nodiscard]] const LogCapture& Logs() const noexcept { return logs_; }
  [[nodiscard]] const Mode& CurrentMode() const noexcept { return config_.mode; }
  [[nodiscard]] bool WantsTextInput() const noexcept {
    return context_ && context_->WantsTextInput();  // none after a failed frame or a restart
  }

 private:
  // The frame is gone; its capture is kept, in case the next frame would rasterize the same.
  void DropFrame() {
    has_frame_ = false;
    content_ = {};
    captured_ = false;
    showing_ = false;
  }

  // A new context has new textures: no later frame may reuse the capture.
  void ForgetCapture() {
    capture_ = {};
    capture_key_.Clear();
    capture_stats_ = {};
  }

  [[nodiscard]] bool Recapture();

  SessionConfig config_;
  std::unique_ptr<HostAdapter> owned_adapter_;  // the default adapter, when none was given
  HostAdapter* adapter_;
  std::unique_ptr<ArgsInstance> args_;
  CanvasLayout layout_;
  LogCapture logs_;
  ActionLog actions_;
  CtxState state_;
  Random rng_;
  ForcedStates forced_{config_.forced};
  SessionSink sink_{actions_, logs_, forced_, state_};
  std::unique_ptr<StoryContext> context_;  // made by the next frame after a (re)start or failure
  bool has_frame_ = false;
  Rect content_{};
  Rgba8 background_{};     // the frame's, under its picture
  bool captured_ = false;  // Capture() has looked at the current frame
  bool showing_ = false;   // and found a picture: capture_
  Image capture_;
  CaptureKey capture_key_;  // what capture_ was rasterized from
  CaptureKey next_key_;     // the current frame's, kept to reuse its memory
  std::uint64_t capture_version_ = 0;
  render::RenderStats capture_stats_;
  Image no_target_;  // an empty image: rendering into it only acknowledges texture requests
};

Expected<FrameMetrics> StorySession::Impl::Frame(const FrameInput& input) {
  DropFrame();
  logs_.SetFrame(state_.frame);
  const std::size_t warnings_before = logs_.CountAtLeast(LogLevel::kWarn);
  Expected<FrameMetrics> metrics = FrameMetrics{};
  const Expected<void> trapped = RunTrapped(logs_, [&] {
    if (!context_) {
      context_ = std::make_unique<StoryContext>(logs_, *adapter_, config_.mode);
    }
    const CurrentContextGuard active = context_->Activate();
    context_->ReclaimMode(*adapter_, config_.mode);
    Ctx ctx(sink_, state_, rng_);
    metrics = DriveFrame({.layout = &layout_,
                          .adapter = adapter_,
                          .args = args_.get(),
                          .ctx = &ctx,
                          .logs = &logs_,
                          .input = &input,
                          .forced = &forced_});
    // The host's, so asked for here, where what it throws fails the frame.
    background_ = BackgroundColour(layout_.background, *adapter_, ImGui::GetStyle());
    context_->Renderer().Render(*ImGui::GetDrawData(), no_target_);
    CheckTextureIds(*ImGui::GetDrawData());  // the capture would meet them outside the trap
    content_ = CaptureRegion(layout_);       // last: a frame that fails shows nothing
  });
  if (!trapped) {
    context_.reset();  // an assertion or a host exception left it in an undefined state
    forced_.Reset();
    ForgetCapture();
    return Unexpected(trapped.error());
  }
  has_frame_ = true;
  const int frame = state_.frame++;
  state_.time += static_cast<double>(FrameDeltaTime(input));
  if (metrics) {
    metrics->frame = frame;
    metrics->warnings = static_cast<int>(logs_.CountAtLeast(LogLevel::kWarn) - warnings_before);
  }
  return metrics;
}

// Rasterizes the current frame into capture_, unless capture_ was rasterized from exactly what
// this frame would rasterize. False when the frame has nothing to capture.
bool StorySession::Impl::Recapture() {
  if (!has_frame_ || !context_ || content_.Empty()) {
    return false;
  }
  const CurrentContextGuard active = context_->Activate();
  const ImDrawData* draw_data = ImGui::GetDrawData();
  if (draw_data == nullptr) {
    return false;
  }
  // Only the captured part is rasterized: the view shifts the display origin to it.
  ImDrawData view = *draw_data;  // shares the draw lists
  view.DisplayPos = ImVec2(static_cast<float>(content_.x), static_cast<float>(content_.y));
  view.DisplaySize =
      ImVec2(static_cast<float>(content_.width), static_cast<float>(content_.height));
  const Rgba8 background = background_;
  const bool transparent = IsTransparentZone(layout_.background);
  next_key_.Assign(view, background, transparent, context_->Renderer().TextureGeneration());
  if (next_key_ == capture_key_) {
    return true;  // the same picture as before
  }
  // The frame's pixel density: the renderer maps positions through FramebufferScale.
  const float density = view.FramebufferScale.x;
  capture_ = Image(static_cast<int>(std::lround(static_cast<float>(content_.width) * density)),
                   static_cast<int>(std::lround(static_cast<float>(content_.height) * density)),
                   background);
  context_->Renderer().Render(view, capture_, &capture_stats_);
  if (transparent) {
    Unpremultiply(capture_);  // blending onto transparent black leaves premultiplied colour
  }
  std::swap(capture_key_, next_key_);
  capture_version_ = NextCaptureVersion();
  return true;
}

Expected<std::unique_ptr<StorySession>> StorySession::Create(const StoryEntry& story,
                                                             const SessionConfig& config) {
  if (!story.make_args) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("Story '{}' has no args factory", story.id)});
  }
  std::unique_ptr<HostAdapter> owned;
  HostAdapter* adapter = config.adapter;
  if (adapter == nullptr) {
    owned = std::make_unique<DefaultHostAdapter>();
    adapter = owned.get();
  }
  if (Expected<void> valid = ValidateMode(config.mode, adapter->Modes()); !valid) {
    return Unexpected(std::move(valid).error());
  }
  std::unique_ptr<ArgsInstance> args = story.make_args();
  if (!args) {
    return Unexpected(Error{.code = ErrorCode::kInternal,
                            .message = std::format("Story '{}' made no args", story.id)});
  }
  auto impl = std::make_unique<Impl>(story, config, std::move(owned), *adapter, std::move(args));
  // The constructor is private, so std::make_unique cannot call it.
  return std::unique_ptr<StorySession>(new StorySession(std::move(impl)));  // NOLINT(*-make-unique)
}

StorySession::StorySession(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
StorySession::~StorySession() = default;

ArgsInstance& StorySession::Args() {
  return impl_->Args();
}
Expected<void> StorySession::ApplyArgsJson(const Json& partial, describe::ReadOnly read_only) {
  return impl_->ApplyArgsJson(partial, read_only);
}
void StorySession::ResetArgs() {
  impl_->Args().Reset();
}
void StorySession::Restart() {
  impl_->Restart();
}
Expected<FrameMetrics> StorySession::Frame(const FrameInput& input) {
  return impl_->Frame(input);
}
Expected<std::vector<FrameMetrics>> StorySession::Settle(const RenderOptions& options) {
  return impl_->Settle(options);
}
const Image& StorySession::Capture() {
  return impl_->Capture();
}
std::uint64_t StorySession::CaptureVersion() const {
  return impl_->CaptureVersion();
}
const render::RenderStats& StorySession::CaptureStats() const {
  return impl_->CaptureStats();
}
Rect StorySession::ContentRect() const {
  return impl_->ContentRect();
}
Rect StorySession::Canvas() const {
  return impl_->Canvas();
}
const ActionLog& StorySession::Actions() const {
  return impl_->Actions();
}
const LogCapture& StorySession::Logs() const {
  return impl_->Logs();
}
const Mode& StorySession::CurrentMode() const {
  return impl_->CurrentMode();
}
bool StorySession::WantsTextInput() const {
  return impl_->WantsTextInput();
}

}  // namespace dsb::harness
