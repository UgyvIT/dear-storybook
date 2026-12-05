#include "story_context.h"

#include <imgui.h>

#include "canvas_layout.h"

namespace dsb::harness {

StoryContext::StoryContext(LogCapture& logs, HostAdapter& adapter, const Mode& mode)
    : scope_(logs) {
  const CurrentContextGuard active = scope_.Activate();
  // The host's code runs before the backend is attached: if it fails, the context can be
  // destroyed without the backend's shutdown.
  adapter.LoadFonts(ModeScale(mode));
  adapter.ApplyMode(mode);
  renderer_.SetupBackend(ImGui::GetIO(), ImGui::GetPlatformIO());
}

StoryContext::~StoryContext() {
  const CurrentContextGuard active = scope_.Activate();
  renderer_.Shutdown(ImGui::GetIO(), ImGui::GetPlatformIO());
}

}  // namespace dsb::harness
