#pragma once

#include "dsb/base/expected.h"
#include "dsb/core/args_instance.h"
#include "dsb/core/ctx.h"
#include "dsb/core/host_adapter.h"
#include "dsb/harness/frame_input.h"
#include "dsb/harness/log_capture.h"
#include "dsb/harness/metrics.h"

#include "canvas_layout.h"
#include "forced_states.h"

namespace dsb::harness {

/// What one story frame works with; all borrowed, none null.
struct FrameJob {
  const CanvasLayout* layout = nullptr;
  HostAdapter* adapter = nullptr;
  ArgsInstance* args = nullptr;
  Ctx* ctx = nullptr;
  LogCapture* logs = nullptr;
  const FrameInput* input = nullptr;
  ForcedStates* forced = nullptr;
};

/// The time step of a frame with `input`: its delta_time, or 1/60 s for one that is not a
/// positive number. ImGui's clock and the story's both advance by it.
[[nodiscard]] float FrameDeltaTime(const FrameInput& input) noexcept;

/// How a story is settled: `frames` frames, frame `settle` (counted from 0) with the long time
/// step. Not the first frame, which starts what a story times from it: the third from the end,
/// or after a forced hover or press (`extra_frames`, ForcedStates::ExtraSettleFrames) has begun,
/// with two frames after it for a tooltip its delay unlocks.
struct SettlePlan {
  int frames = 0;
  int settle = 0;
};
[[nodiscard]] SettlePlan PlanSettling(int warmup_frames, int extra_frames) noexcept;

/// Runs one frame on the current context: queues the input (with the forced states' mouse),
/// sizes the display to the canvas, lets the adapter prepare, and draws the story in its
/// window, inside the forced states, between NewFrame and Render.
///
/// ImGui stacks the story leaves unbalanced are repaired right after it returns (each repair
/// is logged as a warning), so its window still ends cleanly. An exception thrown by the story
/// is logged and returned as an Error once the frame is finished, leaving the context usable.
/// A failed IM_ASSERT propagates as ImGuiAssertError.
///
/// The metrics' frame and warnings are left for the caller.
[[nodiscard]] Expected<FrameMetrics> DriveFrame(const FrameJob& job);

}  // namespace dsb::harness
