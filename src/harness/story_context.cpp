#include "story_context.h"

#include <imgui.h>
#include <imgui_internal.h>

#include "canvas_layout.h"

namespace dsb::harness {
namespace {

// The context the adapter last applied a mode in; process-wide, like the adapter's globals.
ImGuiContext*& ModeOwner() noexcept {
  static ImGuiContext* owner = nullptr;
  return owner;
}

}  // namespace

StoryContext::StoryContext(LogCapture& logs, HostAdapter& adapter, const Mode& mode)
    : scope_(logs) {
  const CurrentContextGuard active = scope_.Activate();
  // The host's code runs before the backend is attached: if it fails, the context can be
  // destroyed without the backend's shutdown. Its globals belong to no context until it is done:
  // a failure halfway can leave them pointing into this one.
  ModeOwner() = nullptr;
  adapter.LoadFonts(ModeScale(mode));
  adapter.ApplyMode(mode);
  renderer_.SetupBackend(ImGui::GetIO(), ImGui::GetPlatformIO());
  ModeOwner() = ImGui::GetCurrentContext();
  // A story is drawn to be looked at and tested: a link in it (ImGui::TextLinkOpenURL) must not
  // start a program, as ImGui's default handler does (xdg-open, open), from a test run, an MCP
  // render or the canvas.
  ImGui::GetPlatformIO().Platform_OpenInShellFn = nullptr;
}

StoryContext::~StoryContext() {
  const CurrentContextGuard active = scope_.Activate();
  if (ModeOwner() == ImGui::GetCurrentContext()) {
    ModeOwner() = nullptr;  // a later context may get the same address
  }
  renderer_.Shutdown(ImGui::GetIO(), ImGui::GetPlatformIO());
}

void StoryContext::ReclaimMode(HostAdapter& adapter, const Mode& mode) const {
  if (ModeOwner() == scope_.Get()) {
    return;
  }
  const CurrentContextGuard active = scope_.Activate();
  ModeOwner() = nullptr;  // as in the constructor
  adapter.ApplyMode(mode);
  ModeOwner() = scope_.Get();
}

ImGuiMouseCursor StoryContext::RequestedCursor() const noexcept {
  return scope_.Get()->MouseCursor;
}

bool StoryContext::WantsTextInput() const noexcept {
  // As of the frame just drawn: io.WantTextInput follows a frame later.
  return scope_.Get()->WantTextInputNextFrame == 1;
}

}  // namespace dsb::harness
