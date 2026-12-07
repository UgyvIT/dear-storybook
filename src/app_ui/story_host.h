#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "dsb/base/error.h"
#include "dsb/harness/frame_input.h"
#include "dsb/harness/metrics.h"
#include "dsb/harness/story_session.h"
#include "dsb/services/workbench_service.h"

#include "canvas_texture.h"

namespace dsb::app_ui {

/// The selected story, live. It holds the story's StorySession (which draws in its own ImGui
/// context), steps it once per workbench frame with the canvas input, and keeps its latest
/// picture in a CanvasTexture of the workbench's context for the canvas panel.
///
/// A frame that fails (an ImGui assert or an exception in the story) stops the stepping and is
/// kept as Failure() for the canvas to show, with the last good picture, until Restart().
class StoryHost {
 public:
  /// `service` must outlive the host.
  explicit StoryHost(const services::WorkbenchService& service) noexcept : service_(&service) {}

  /// Opens `params`, replacing the current story. On failure there is no session and
  /// Failure() says why.
  void Open(const services::SessionParams& params);

  /// Reopens the current story in another mode, forced state or background, keeping its
  /// current args (what the user set in the controls survives a theme switch).
  void Reconfigure(const Mode& mode, const ForcedState& forced, const std::string& background);

  /// No story: the canvas shows its empty state, and the last story's picture goes.
  void Close();

  /// Runs one story frame with `input` and refreshes the texture. Call once per workbench
  /// frame between NewFrame and Render. Does nothing without a session or after a failure.
  void Tick(const harness::FrameInput& input);

  /// Starts the story over in a fresh context, keeping its args, and clears a failed frame.
  void Restart();
  /// Back to the story's initial args.
  void ResetArgs();

  [[nodiscard]] harness::StorySession* Session() noexcept { return session_.get(); }
  [[nodiscard]] const harness::StorySession* Session() const noexcept { return session_.get(); }
  /// Grows each time the args are replaced from outside the controls: by Open (another story,
  /// or the same one afresh) and by ResetArgs. Reconfigure and Restart keep them.
  [[nodiscard]] std::uint64_t ArgsGeneration() const noexcept { return args_generation_; }
  /// Grows each time the workbench opens, reopens, restarts or resets the story: Open,
  /// Reconfigure, Restart, ResetArgs and Close. The Controls panel's edits, which change the args
  /// in place, keep it.
  [[nodiscard]] std::uint64_t Generation() const noexcept { return generation_; }
  /// What was last opened (or reconfigured), also when opening failed.
  [[nodiscard]] const services::SessionParams& Params() const noexcept { return params_; }
  [[nodiscard]] const CanvasTexture& Texture() const noexcept { return texture_; }
  /// The texture's picture in canvas pixels: the texture's size divided by the pixel density
  /// it was drawn at. Zero before the open story's first picture: opening another story drops
  /// the picture, while reopening the same one in another mode keeps it until the next.
  [[nodiscard]] ImVec2 PictureSize() const noexcept { return picture_size_; }
  /// Why the story could not be opened or why its last frame failed.
  [[nodiscard]] const std::optional<Error>& Failure() const noexcept { return failure_; }
  /// The last successful frame's metrics.
  [[nodiscard]] const harness::FrameMetrics& Metrics() const noexcept { return metrics_; }

  /// Frees the texture; call at shutdown while the workbench context still exists.
  void Release() { texture_.Release(); }

 private:
  void Replace(const services::SessionParams& params);

  const services::WorkbenchService* service_;
  services::SessionParams params_;
  std::unique_ptr<harness::StorySession> session_;
  CanvasTexture texture_;
  ImVec2 picture_size_{};
  std::optional<Error> failure_;
  harness::FrameMetrics metrics_;
  std::uint64_t args_generation_ = 0;
  std::uint64_t generation_ = 0;
};

}  // namespace dsb::app_ui
