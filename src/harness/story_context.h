#pragma once

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/harness/log_capture.h"
#include "dsb/render/software_renderer.h"

#include "imgui_context_scope.h"

namespace dsb::harness {

/// One ImGui context of a story session, ready to draw: the host's fonts loaded, its mode
/// applied and the software renderer attached as the backend.
class StoryContext {
 public:
  /// `logs` and `adapter` must outlive the context. A failed IM_ASSERT in the adapter's code
  /// propagates; the half-made context is then cleaned up.
  StoryContext(LogCapture& logs, HostAdapter& adapter, const Mode& mode);
  StoryContext(const StoryContext&) = delete;
  StoryContext& operator=(const StoryContext&) = delete;
  StoryContext(StoryContext&&) = delete;
  StoryContext& operator=(StoryContext&&) = delete;
  ~StoryContext();

  [[nodiscard]] CurrentContextGuard Activate() const noexcept { return scope_.Activate(); }
  [[nodiscard]] render::SoftwareRenderer& Renderer() noexcept { return renderer_; }

 private:
  ImGuiContextScope scope_;  // destroyed last
  render::SoftwareRenderer renderer_;
};

}  // namespace dsb::harness
