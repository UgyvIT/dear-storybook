#pragma once

#include <string_view>

#include "dsb/base/log.h"
#include "dsb/base/random.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/mode.h"

namespace dsb {

/// Receives what a story reports through its Ctx. Implemented by the harness (action log,
/// log capture, forced-state targeting); NullCtxSink discards everything.
class CtxSink {
 public:
  CtxSink() = default;
  CtxSink(const CtxSink&) = delete;
  CtxSink& operator=(const CtxSink&) = delete;
  CtxSink(CtxSink&&) = delete;
  CtxSink& operator=(CtxSink&&) = delete;
  virtual ~CtxSink() = default;

  virtual void OnAction(std::string_view name, std::string_view payload) = 0;
  virtual void OnLog(LogLevel level, std::string_view text) = 0;
  virtual void OnMarkTarget() = 0;
};

class NullCtxSink final : public CtxSink {
 public:
  void OnAction(std::string_view /*name*/, std::string_view /*payload*/) override {}
  void OnLog(LogLevel /*level*/, std::string_view /*text*/) override {}
  void OnMarkTarget() override {}
};

/// The per-frame state the harness owns and a Ctx reads.
struct CtxState {
  Mode mode{};
  ForcedState forced{};
  double time = 0.0;  ///< Seconds since the story started, advanced by a fixed step.
  int frame = 0;
};

/// What a story's render function can use besides its props: report actions and log lines,
/// mark the target of forced states, and read the mode, the deterministic clock and the
/// session's random generator. Never use wall-clock time or global random state in a story:
/// snapshots must be reproducible.
class Ctx {
 public:
  /// The harness keeps `sink`, `state` and `rng` alive for the Ctx's lifetime.
  Ctx(CtxSink& sink, const CtxState& state, Random& rng) noexcept
      : sink_(&sink), state_(&state), rng_(&rng) {}

  /// Reports a user-facing event ("clicked", "toggled") for the Actions panel.
  void Action(std::string_view name, std::string_view payload = {}) {
    sink_->OnAction(name, payload);
  }
  void Log(LogLevel level, std::string_view text) { sink_->OnLog(level, text); }
  /// The last ImGui item becomes the target that forced states (hover, focus, ...) apply to.
  void MarkTarget() { sink_->OnMarkTarget(); }

  [[nodiscard]] const Mode& CurrentMode() const noexcept { return state_->mode; }
  [[nodiscard]] const ForcedState& Forced() const noexcept { return state_->forced; }
  [[nodiscard]] double Time() const noexcept { return state_->time; }
  [[nodiscard]] int Frame() const noexcept { return state_->frame; }
  /// Animations should jump to their end state when this is set.
  [[nodiscard]] bool ReducedMotion() const noexcept { return state_->mode.reduced_motion; }
  /// Seeded identically for every render of a story.
  [[nodiscard]] Random& Rng() noexcept { return *rng_; }

 private:
  CtxSink* sink_;
  const CtxState* state_;
  Random* rng_;
};

}  // namespace dsb
