#pragma once

#include <imgui.h>

#include "dsb/harness/log_capture.h"

namespace dsb::harness {

/// Makes an ImGui context current until destroyed, then restores the one that was current.
class CurrentContextGuard {
 public:
  explicit CurrentContextGuard(ImGuiContext* context) noexcept;
  CurrentContextGuard(const CurrentContextGuard&) = delete;
  CurrentContextGuard& operator=(const CurrentContextGuard&) = delete;
  CurrentContextGuard(CurrentContextGuard&&) = delete;
  CurrentContextGuard& operator=(CurrentContextGuard&&) = delete;
  ~CurrentContextGuard();

 private:
  ImGuiContext* previous_;
};

/// The private Dear ImGui context of one story session, set up for reproducible, headless use:
/// its own font atlas and clipboard; no settings or log files; no cursor blinking or software
/// cursor; keyboard navigation on; and
/// recoverable usage errors (IM_ASSERT_USER_ERROR) reported to a LogCapture as warnings
/// instead of asserting or opening error tooltips.
///
/// The context is not current outside Activate(), so a story can be driven in the middle of
/// another context's frame (the GUI hosts stories inside its own).
class ImGuiContextScope {
 public:
  /// `logs` must outlive the scope.
  explicit ImGuiContextScope(LogCapture& logs);
  ImGuiContextScope(const ImGuiContextScope&) = delete;
  ImGuiContextScope& operator=(const ImGuiContextScope&) = delete;
  ImGuiContextScope(ImGuiContextScope&&) = delete;
  ImGuiContextScope& operator=(ImGuiContextScope&&) = delete;
  ~ImGuiContextScope();

  /// Makes the context current until the guard ends.
  [[nodiscard]] CurrentContextGuard Activate() const noexcept {
    return CurrentContextGuard(context_);
  }
  /// The text the story copied or cut in the frame just drawn, or null when it did neither in
  /// that frame; copying the same text again counts as a copy. Valid until the next frame.
  [[nodiscard]] const char* CopiedText() const noexcept;
  [[nodiscard]] ImGuiContext* Get() const noexcept { return context_; }

  /// What the clipboard handlers of the context share with the scope: its platform user data.
  struct Clipboard {
    int copied_frame = -1;  // the frame in which the story last copied or cut
  };

 private:
  Clipboard clipboard_;  // before context_, which points to it
  ImGuiContext* context_;
};

}  // namespace dsb::harness
