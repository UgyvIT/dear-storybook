#include "story_host.h"

#include <memory>
#include <string>
#include <utility>

#include "dsb/describe/json_codec.h"

namespace dsb::app_ui {

void StoryHost::Open(const services::SessionParams& params) {
  ++args_generation_;
  Replace(params);
}

void StoryHost::Replace(const services::SessionParams& params) {
  ++generation_;
  if (params.story != params_.story) {
    texture_.Retire();  // under another story's failure, or its first frame, it does not belong
    picture_size_ = {};
  }
  params_ = params;
  session_.reset();
  failure_.reset();
  metrics_ = {};
  Expected<std::unique_ptr<harness::StorySession>> session = service_->OpenSession(params_);
  if (!session) {
    failure_ = std::move(session).error();
    return;
  }
  session_ = std::move(session).value();
}

void StoryHost::Reconfigure(const Mode& mode, const ForcedState& forced,
                            const std::string& background) {
  services::SessionParams params = params_;
  params.mode = mode;
  params.forced = forced;
  params.background = background;
  if (session_) {
    params.args = describe::ToJson(session_->Args().Reflect());
    params.read_only = describe::ReadOnly::kSet;  // the props' own values, read-only ones too
  }
  Replace(params);
}

void StoryHost::Close() {
  ++generation_;
  texture_.Retire();
  picture_size_ = {};
  params_ = {};
  session_.reset();
  failure_.reset();
  metrics_ = {};
}

void StoryHost::Tick(const harness::FrameInput& input) {
  if (!session_ || failure_) {
    return;
  }
  const Expected<harness::FrameMetrics> metrics = session_->Frame(input);
  if (!metrics) {
    failure_ = metrics.error();
    return;
  }
  metrics_ = *metrics;
  const Image& capture = session_->Capture();
  if (!capture.Empty()) {  // an empty capture keeps the last picture, and its size
    const Rect content = session_->ContentRect();
    picture_size_ = ImVec2(static_cast<float>(content.width), static_cast<float>(content.height));
  }
  texture_.Update(capture, session_->CaptureVersion(), session_->CaptureDamage());
}

void StoryHost::Restart() {
  if (!session_) {
    return;
  }
  session_->Restart();
  failure_.reset();
  metrics_ = {};  // the new run has no frame yet, and its logs no warnings
  ++generation_;
}

void StoryHost::ResetArgs() {
  if (session_) {
    session_->ResetArgs();
    ++args_generation_;
    ++generation_;
  }
}

}  // namespace dsb::app_ui
