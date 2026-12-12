#include "imgui_context_scope.h"

#include <cstddef>
#include <cstring>
#include <string>

#include <imgui_internal.h>

namespace dsb::harness {
namespace {

void ReportRecoverableError(ImGuiContext* /*context*/, void* user_data, const char* message) {
  static_cast<LogCapture*>(user_data)->Add(LogLevel::kWarn, LogSource::kImGuiError,
                                           std::string(message));
}

void Configure(ImGuiIO& io) {
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.ConfigInputTextCursorBlink = false;
  io.MouseDrawCursor = false;
  io.MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
  // Keyboard navigation as in a typical application: Tab moves focus, and focus rings can show.
  io.ConfigFlags = static_cast<ImGuiConfigFlags>(static_cast<unsigned>(io.ConfigFlags)
                                                 | ImGuiConfigFlags_NavEnableKeyboard);
  // Recover from usage errors and report them through the callback only: an assert would end
  // the session, a tooltip would appear in the snapshot, and the debug log only grows.
  io.ConfigErrorRecovery = true;
  io.ConfigErrorRecoveryEnableAssert = false;
  io.ConfigErrorRecoveryEnableTooltip = false;
  io.ConfigErrorRecoveryEnableDebugLog = false;
}

// The context's own clipboard. Without a platform backend Dear ImGui keeps one everywhere but
// on Windows, where its default is the system's: a story would paste what another story, or
// another program, left there, and overwrite it from a test run. ImGuiPlatformIO's callback
// types fix the non-const context.
const char* OwnClipboardText(ImGuiContext* context) {  // NOLINT(misc-const-correctness)
  const ImVector<char>& text = context->ClipboardHandlerData;
  return text.empty() ? nullptr : text.begin();
}

void SetOwnClipboardText(ImGuiContext* context, const char* text) {
  static_cast<ImGuiContextScope::Clipboard*>(context->PlatformIO.Platform_ClipboardUserData)
      ->copied_frame = context->FrameCount;
  const std::size_t length = std::strlen(text);
  context->ClipboardHandlerData.resize(static_cast<int>(length) + 1);
  std::memcpy(context->ClipboardHandlerData.Data, text, length + 1);  // with the terminator
}

// A new context with its own font atlas, configured; the current context is left unchanged
// (ImGui::CreateContext would make the new one current if there was none).
ImGuiContext* CreateConfiguredContext(LogCapture& logs, ImGuiContextScope::Clipboard& clipboard) {
  ImGuiContext* const previous = ImGui::GetCurrentContext();
  ImGuiContext* const context = ImGui::CreateContext();
  ImGui::SetCurrentContext(context);
  Configure(ImGui::GetIO());
  ImGui::GetPlatformIO().Platform_ClipboardUserData = &clipboard;
  ImGui::GetPlatformIO().Platform_GetClipboardTextFn = &OwnClipboardText;
  ImGui::GetPlatformIO().Platform_SetClipboardTextFn = &SetOwnClipboardText;
  context->ErrorCallback = &ReportRecoverableError;
  context->ErrorCallbackUserData = &logs;
  ImGui::SetCurrentContext(previous);
  return context;
}

}  // namespace

CurrentContextGuard::CurrentContextGuard(ImGuiContext* context) noexcept
    : previous_(ImGui::GetCurrentContext()) {
  ImGui::SetCurrentContext(context);
}

CurrentContextGuard::~CurrentContextGuard() {
  ImGui::SetCurrentContext(previous_);
}

ImGuiContextScope::ImGuiContextScope(LogCapture& logs)
    : context_(CreateConfiguredContext(logs, clipboard_)) {}

const char* ImGuiContextScope::CopiedText() const noexcept {
  return clipboard_.copied_frame == context_->FrameCount ? OwnClipboardText(context_) : nullptr;
}

ImGuiContextScope::~ImGuiContextScope() {
  ImGui::DestroyContext(context_);  // restores the current context unless it was this one
}

}  // namespace dsb::harness
