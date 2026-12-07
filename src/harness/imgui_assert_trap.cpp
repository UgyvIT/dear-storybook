#include "imgui_assert_trap.h"

#include <exception>
#include <format>
#include <functional>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <imgui.h>

#ifdef DSB_IMGUI_CONFIG
#include "dsb_imgui_support.h"
#endif

namespace dsb::harness {
namespace {

[[noreturn]] void ThrowAssertError(const char* expression, const char* file, int line) {
  throw ImGuiAssertError(expression != nullptr ? expression : "", file != nullptr ? file : "",
                         line);
}

// A frame failed by the host's code (its adapter) or the harness: logged, and returned.
Unexpected<Error> HostFailure(LogCapture& logs, std::string_view what) {
  Error error{.code = ErrorCode::kInternal,
              .message = std::format("The frame failed outside the story: {}", what)};
  logs.Add(LogLevel::kError, LogSource::kHarness, error.message);
  return Unexpected(std::move(error));
}

}  // namespace

ImGuiAssertError::ImGuiAssertError(std::string expression, std::string file, int line)
    : std::runtime_error(std::format("ImGui assertion failed: {} ({}:{})", expression, file, line)),
      expression_(std::move(expression)),
      file_(std::move(file)),
      line_(line) {}

Error ImGuiAssertError::ToError() const {
  return {.code = ErrorCode::kInternal,
          .message = std::format("ImGui assertion failed: {}", expression_),
          .context = std::format("{}:{}", file_, line_)};
}

#ifdef DSB_IMGUI_CONFIG

ImGuiAssertTrap::ImGuiAssertTrap() noexcept : previous_(SetImGuiAssertHandler(&ThrowAssertError)) {}

ImGuiAssertTrap::~ImGuiAssertTrap() {
  SetImGuiAssertHandler(previous_);
}

bool ImGuiAssertTrap::Available() noexcept {
  return true;
}

#else

ImGuiAssertTrap::ImGuiAssertTrap() noexcept = default;
ImGuiAssertTrap::~ImGuiAssertTrap() = default;

bool ImGuiAssertTrap::Available() noexcept {
  return false;
}

#endif

Expected<void> RunTrapped(LogCapture& logs, const std::function<void()>& body) {
  const ImGuiAssertTrap trap;
  try {
    body();
  } catch (const ImGuiAssertError& failure) {
    Error error = failure.ToError();
    logs.Add(LogLevel::kError, LogSource::kImGuiAssert,
             std::format("{} at {}", error.message, error.context));
    return Unexpected(std::move(error));
  } catch (const std::exception& failure) {
    return HostFailure(logs, failure.what());
  } catch (...) {
    return HostFailure(logs, "an exception not derived from std::exception");
  }
  return {};
}

}  // namespace dsb::harness
