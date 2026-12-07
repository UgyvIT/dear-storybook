#pragma once

#include <functional>
#include <stdexcept>
#include <string>

#include "dsb/base/error.h"
#include "dsb/base/expected.h"
#include "dsb/harness/log_capture.h"

namespace dsb::harness {

/// A failed IM_ASSERT, thrown out of the ImGui call while an ImGuiAssertTrap is installed.
class ImGuiAssertError : public std::runtime_error {
 public:
  ImGuiAssertError(std::string expression, std::string file, int line);

  [[nodiscard]] const std::string& Expression() const noexcept { return expression_; }
  [[nodiscard]] const std::string& File() const noexcept { return file_; }
  [[nodiscard]] int Line() const noexcept { return line_; }
  /// kInternal, naming the expression, with "<file>:<line>" as context.
  [[nodiscard]] Error ToError() const;

 private:
  std::string expression_;
  std::string file_;
  int line_;
};

/// While alive, a failed IM_ASSERT throws ImGuiAssertError instead of ending the process; the
/// previous handler is restored afterwards. The handler slot is process-wide, so traps belong
/// to the one thread that drives ImGui.
///
/// Only the ImGui that DearStorybook builds routes IM_ASSERT to a replaceable handler. With a
/// consumer-supplied ImGui (DSB_IMGUI_TARGET) the trap does nothing and an assert ends the
/// process, as it would in the consumer's application.
class ImGuiAssertTrap {
 public:
  ImGuiAssertTrap() noexcept;
  ImGuiAssertTrap(const ImGuiAssertTrap&) = delete;
  ImGuiAssertTrap& operator=(const ImGuiAssertTrap&) = delete;
  ImGuiAssertTrap(ImGuiAssertTrap&&) = delete;
  ImGuiAssertTrap& operator=(ImGuiAssertTrap&&) = delete;
  ~ImGuiAssertTrap();

  /// Whether failed asserts can be trapped in this build.
  [[nodiscard]] static bool Available() noexcept;

 private:
  void (*previous_)(const char*, const char*, int) = nullptr;
};

/// Runs `body` under an ImGuiAssertTrap. A failed IM_ASSERT is logged to `logs` (an error from
/// imgui-assert) and returned as an Error, and so is an exception from code around the story
/// (an error from the harness), such as a host adapter that cannot load its fonts; a story's
/// own exceptions are caught closer to it. The ImGui context it happened in is then in an
/// undefined state: the caller must destroy it.
[[nodiscard]] Expected<void> RunTrapped(LogCapture& logs, const std::function<void()>& body);

}  // namespace dsb::harness
