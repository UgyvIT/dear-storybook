#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <imgui.h>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/args_instance.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/frame_input.h"
#include "dsb/harness/log_capture.h"
#include "dsb/harness/metrics.h"
#include "dsb/harness/session_config.h"
#include "dsb/image/image.h"
#include "dsb/render/software_renderer.h"

namespace dsb::harness {

/// One story, live: its args, a private ImGui context styled by the host adapter, and what
/// the story reported. Every front end draws stories through a session: snapshot tests and
/// the CLI step it a few frames and capture once, the GUI steps it every frame with the
/// user's input.
///
/// The story is drawn in a borderless window. With an auto viewport the window sizes itself
/// to its content and the capture is cropped to it (and to any popup or tooltip) plus the
/// padding; with a fixed viewport the canvas is the viewport and the capture is all of it.
///
/// A failed IM_ASSERT, an exception thrown by the story, or one from the host adapter's code ends
/// only the frame: the frame returns an Error naming it. After an assertion or a host exception
/// the next frame starts a fresh context; after the story's own exception the context goes on,
/// the stacks the story left open repaired. Recoverable ImGui usage errors are logged as
/// warnings.
///
/// Sessions belong to the thread that creates them: ImGui and the assertion hook are not
/// thread-safe.
/// How one capture differs from an earlier one (StorySession::CaptureDamage).
struct CaptureChange {
  std::uint64_t since = 0;  ///< The capture version the rest of the picture is the same as.
  Rect rect{};              ///< Where it differs, in capture pixels.
  bool operator==(const CaptureChange&) const = default;
};

class StorySession {
 public:
  /// Fails when the story cannot make args or the mode is not one the host supports.
  [[nodiscard]] static Expected<std::unique_ptr<StorySession>> Create(const StoryEntry& story,
                                                                      const SessionConfig& config);
  StorySession(const StorySession&) = delete;
  StorySession& operator=(const StorySession&) = delete;
  StorySession(StorySession&&) = delete;
  StorySession& operator=(StorySession&&) = delete;
  ~StorySession();

  /// The live props.
  [[nodiscard]] ArgsInstance& Args();
  /// Overrides some of the live props from JSON ({"label": "Save"}). Read-only fields are
  /// refused unless `read_only` is kSet: the props' own values coming back. A refused change
  /// leaves the props as they were.
  [[nodiscard]] Expected<void> ApplyArgsJson(
      const Json& partial, describe::ReadOnly read_only = describe::ReadOnly::kRefuse);
  /// Back to the story's initial args.
  void ResetArgs();

  /// Starts over in a new ImGui context: clears widget state, the clock, the random
  /// generator, logs and actions. The args are kept.
  void Restart();
  /// Runs one frame with `input`.
  [[nodiscard]] Expected<FrameMetrics> Frame(const FrameInput& input = {});
  /// Runs the frames of `options` without input (more with forced hover or press, see
  /// ForcedState) and returns the metrics of each, in order; stops at the first failure.
  [[nodiscard]] Expected<std::vector<FrameMetrics>> Settle(const RenderOptions& options = {});

  /// The last frame as an image (see the class comment for its extent); empty before the first
  /// successful frame. Rasterized on first use after a frame, unless that frame would rasterize
  /// exactly as the one before: then the previous image is kept (see CaptureVersion). A frame
  /// that differs only in part is redrawn in the same image, only there (CaptureDamage), so the
  /// reference stays valid and changes with the next Capture().
  [[nodiscard]] const Image& Capture();
  /// Names the picture Capture() returned for the current frame: unique across sessions in the
  /// process, and new each time the session rasterizes. The same version means the same pixels,
  /// so a caller can skip copying or uploading it again. 0 when there is none: before the
  /// frame's Capture(), and when it returned an empty image.
  [[nodiscard]] std::uint64_t CaptureVersion() const;
  /// What the software renderer counted while rasterizing the current capture: only its
  /// changed part, when that was all it redrew (CaptureDamage).
  [[nodiscard]] const render::RenderStats& CaptureStats() const;
  /// Where the current capture differs from the one CaptureChange::since names (ADR 0005): a
  /// caller that shows that one can copy just `rect`. `since` is 0 when the capture was
  /// rasterized whole; `rect` is then all of it.
  [[nodiscard]] CaptureChange CaptureDamage() const;
  /// The part of the canvas Capture() covers, in canvas pixels. Capture() has this size times
  /// the frame's FrameInput::pixel_density.
  [[nodiscard]] Rect ContentRect() const;
  /// The canvas size in pixels: the viewport, or the largest auto canvas, times the scale.
  [[nodiscard]] Rect Canvas() const;

  [[nodiscard]] const ActionLog& Actions() const;
  [[nodiscard]] const LogCapture& Logs() const;
  [[nodiscard]] const Mode& CurrentMode() const;
  // The three below describe the last frame, and only one that succeeded: before the first frame,
  // after a failed one and after Restart() they say no, null and Arrow.

  /// Whether a text field of the story has the keyboard after the last frame. A front end that
  /// passes typing on (FrameInput::text) has the platform deliver it then, as for a field of its
  /// own: SDL sends typed text only while asked to, and a phone shows its keyboard only then.
  [[nodiscard]] bool WantsTextInput() const noexcept;

  /// The text the story copied or cut in the last frame, or null. Valid until the next frame
  /// or restart.
  [[nodiscard]] const char* CopiedText() const noexcept;

  /// The mouse cursor the last frame asked for, independent of keyboard focus. Unchecked: the
  /// story may have set any ImGuiMouseCursor value.
  [[nodiscard]] ImGuiMouseCursor RequestedCursor() const noexcept;

 private:
  class Impl;
  explicit StorySession(std::unique_ptr<Impl> impl);

  std::unique_ptr<Impl> impl_;
};

}  // namespace dsb::harness
