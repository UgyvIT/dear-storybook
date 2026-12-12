#include "frame_driver.h"

#include <algorithm>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <optional>
#include <string>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/image/image.h"

#include "imgui_assert_trap.h"
#include "story_window.h"

namespace dsb::harness {
namespace {

// Keep the host scope inside the current context, including when a story assertion unwinds.
class HostFrame final {
 public:
  HostFrame(HostAdapter& adapter, float delta_time) : adapter_(adapter) {
    adapter_.BeginFrame(delta_time);
  }
  HostFrame(const HostFrame&) = delete;
  HostFrame& operator=(const HostFrame&) = delete;
  HostFrame(HostFrame&&) = delete;
  HostFrame& operator=(HostFrame&&) = delete;
  ~HostFrame() { adapter_.EndFrame(); }

 private:
  HostAdapter& adapter_;
};

// ImGui's Mac behaviour swaps Cmd and Ctrl as a backend hands them over. A KeyEvent already
// names the key as ImGui reports it, so it goes in swapped, and the swap brings it back.
ImGuiKey AsHandedOver(ImGuiKey key, const ImGuiIO& io) noexcept {
  if (!io.ConfigMacOSXBehaviors) {
    return key;
  }
  switch (key) {
    case ImGuiMod_Ctrl:
      return ImGuiMod_Super;
    case ImGuiMod_Super:
      return ImGuiMod_Ctrl;
    case ImGuiKey_LeftCtrl:
      return ImGuiKey_LeftSuper;
    case ImGuiKey_LeftSuper:
      return ImGuiKey_LeftCtrl;
    case ImGuiKey_RightCtrl:
      return ImGuiKey_RightSuper;
    case ImGuiKey_RightSuper:
      return ImGuiKey_RightCtrl;
    default:
      return key;
  }
}

void QueueInput(const FrameInput& input, ImGuiIO& io) {
  if (input.mouse_inside) {
    io.AddMousePosEvent(input.mouse_x, input.mouse_y);
  } else {
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
  }
  for (std::size_t button = 0; button < input.mouse_down.size(); ++button) {
    io.AddMouseButtonEvent(static_cast<int>(button), input.mouse_down.at(button));
  }
  if (input.wheel_x != 0.0F || input.wheel_y != 0.0F) {
    io.AddMouseWheelEvent(input.wheel_x, input.wheel_y);
  }
  for (const KeyEvent& event : input.keys) {
    io.AddKeyEvent(AsHandedOver(event.key, io), event.down);
  }
  if (!input.text.empty()) {
    io.AddInputCharactersUTF8(input.text.c_str());
  }
}

struct StoryOutcome {
  std::int64_t render_time_us = 0;
  std::optional<Error> error;
};

StoryOutcome RunStory(ArgsInstance& args, Ctx& ctx) {
  ImGuiErrorRecoveryState stacks;
  ImGui::ErrorRecoveryStoreState(&stacks);
  StoryOutcome outcome;
  const auto start = std::chrono::steady_clock::now();
  try {
    args.Render(ctx);
  } catch (const ImGuiAssertError&) {
    throw;  // the context is broken; the session discards it
  } catch (const std::exception& failure) {
    outcome.error = Error{.code = ErrorCode::kInternal,
                          .message = std::format("The story threw: {}", failure.what())};
  } catch (...) {
    outcome.error =
        Error{.code = ErrorCode::kInternal,
              .message = "The story threw an exception not derived from std::exception"};
  }
  const auto elapsed = std::chrono::steady_clock::now() - start;
  outcome.render_time_us = std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
  ImGui::ErrorRecoveryTryToRecoverState(&stacks);
  return outcome;
}

// The density asked for, in [1, kMaxPixelDensity], and no denser than an image can be wide: the
// capture covers at most the canvas. 1 for a density that is not a number.
float PixelDensity(float asked, const CanvasLayout& layout) {
  if (std::isnan(asked)) {
    return 1.0F;
  }
  const int longest = std::max({layout.width, layout.height, 1});
  const float fits = static_cast<float>(kMaxImageExtent) / static_cast<float>(longest);
  return std::clamp(asked, 1.0F, std::max(1.0F, std::min(kMaxPixelDensity, fits)));
}

FrameMetrics CountDrawData(const ImDrawData& draw_data) {
  FrameMetrics metrics;
  metrics.vertices = draw_data.TotalVtxCount;
  metrics.indices = draw_data.TotalIdxCount;
  metrics.draw_lists = draw_data.CmdLists.Size;
  for (const ImDrawList* list : draw_data.CmdLists) {
    metrics.draw_commands += list->CmdBuffer.Size;
  }
  return metrics;
}

}  // namespace

float FrameDeltaTime(const FrameInput& input) noexcept {
  // ImGui requires a positive time step after the first frame.
  constexpr float kFallback = 1.0F / 60.0F;
  return std::isfinite(input.delta_time) && input.delta_time > 0.0F ? input.delta_time : kFallback;
}

SettlePlan PlanSettling(int warmup_frames, int extra_frames) noexcept {
  // An auto-sized window measures itself, hidden, in its first frame.
  const int asked = std::max(warmup_frames, 2) + extra_frames;
  const int settle = std::max({asked - 3, extra_frames, 1});
  return {.frames = std::max(asked, settle + (extra_frames > 0 ? 3 : 1)), .settle = settle};
}

Expected<FrameMetrics> DriveFrame(const FrameJob& job) {
  ImGuiIO& io = ImGui::GetIO();
  const float delta_time = FrameDeltaTime(*job.input);
  io.DeltaTime = delta_time;
  io.DisplaySize =
      ImVec2(static_cast<float>(job.layout->width), static_cast<float>(job.layout->height));
  // The viewport takes this as its framebuffer scale, which sets the fonts' rasteriser density.
  const float density = PixelDensity(job.input->pixel_density, *job.layout);
  io.DisplayFramebufferScale = ImVec2(density, density);
  FrameInput input = *job.input;
  job.forced->BeforeFrame(input, io);
  QueueInput(input, io);
  const HostFrame host_frame(*job.adapter, delta_time);

  ImGui::NewFrame();
  BeginStoryWindow(*job.layout);
  job.forced->BeginStory();
  StoryOutcome outcome = RunStory(*job.args, *job.ctx);
  job.forced->EndStory();
  EndStoryWindow();
  ImGui::Render();
  job.forced->AfterFrame();

  if (outcome.error) {
    job.logs->Add(LogLevel::kError, LogSource::kStory, outcome.error->message);
    return Unexpected(std::move(*outcome.error));
  }
  FrameMetrics metrics = CountDrawData(*ImGui::GetDrawData());
  metrics.render_time_us = outcome.render_time_us;
  return metrics;
}

}  // namespace dsb::harness
