#pragma once

#include <optional>
#include <string_view>

#include <imgui.h>

#include "dsb/core/ctx.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/log_capture.h"

namespace dsb::harness {

/// The item a story marked with Ctx::MarkTarget during the current frame, in canvas pixels.
struct MarkedItem {
  ImGuiID id = 0;
  ImVec2 min{};
  ImVec2 max{};
};

/// Where a session's Ctx reports to: actions go to the ActionLog stamped with the story's
/// frame and time, log lines to the LogCapture as "story" entries, and the marked item is
/// remembered until ClearMarkedItem().
class SessionSink final : public CtxSink {
 public:
  /// All three must outlive the sink.
  SessionSink(ActionLog& actions, LogCapture& logs, const CtxState& state) noexcept
      : actions_(&actions), logs_(&logs), state_(&state) {}

  void OnAction(std::string_view name, std::string_view payload) override;
  void OnLog(LogLevel level, std::string_view text) override;
  /// Remembers ImGui's last item; requires a current context inside a frame.
  void OnMarkTarget() override;

  [[nodiscard]] const std::optional<MarkedItem>& MarkedTarget() const noexcept { return marked_; }
  void ClearMarkedTarget() noexcept { marked_.reset(); }

 private:
  ActionLog* actions_;
  LogCapture* logs_;
  const CtxState* state_;
  std::optional<MarkedItem> marked_;
};

}  // namespace dsb::harness
