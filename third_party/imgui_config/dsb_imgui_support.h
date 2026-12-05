#pragma once

// The assertion hook of the Dear ImGui that DearStorybook builds: dsb_imconfig.h routes
// IM_ASSERT here, and the harness installs a handler that turns a failed assertion into an
// error report instead of a crashed process.

namespace dsb {

/// Receives a failed IM_ASSERT. It must not return: abort, or throw to unwind out of the ImGui
/// call. After a throw the ImGui context is in an undefined state and must be destroyed.
using ImGuiAssertHandler = void (*)(const char* expression, const char* file, int line);

/// Installs `handler` for every thread and returns the previous one. nullptr restores the
/// default handler, which prints the assertion to stderr and aborts.
ImGuiAssertHandler SetImGuiAssertHandler(ImGuiAssertHandler handler) noexcept;

/// Called by IM_ASSERT when its expression is false. Aborts if the handler returns.
[[noreturn]] void ImGuiAssertFail(const char* expression, const char* file, int line);

}  // namespace dsb
