#pragma once

#include <string_view>

#include "dsb/core/ctx.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/log_capture.h"

#include "forced_states.h"

namespace dsb::harness {

/// Where a session's Ctx reports to: actions go to the ActionLog stamped with the story's
/// frame and time, log lines to the LogCapture as "story" entries, and the marked target to
/// the forced states.
class SessionSink final : public CtxSink {
 public:
  /// All four must outlive the sink.
  SessionSink(ActionLog& actions, LogCapture& logs, ForcedStates& forced,
              const CtxState& state) noexcept
      : actions_(&actions), logs_(&logs), forced_(&forced), state_(&state) {}

  void OnAction(std::string_view name, std::string_view payload) override;
  void OnLog(LogLevel level, std::string_view text) override;
  void OnMarkTarget() override;

 private:
  ActionLog* actions_;
  LogCapture* logs_;
  ForcedStates* forced_;
  const CtxState* state_;
};

}  // namespace dsb::harness
