#pragma once

#include <imgui.h>

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/harness/log_capture.h"
#include "dsb/render/software_renderer.h"

#include "imgui_context_scope.h"

namespace dsb::harness {

/// One ImGui context of a story session, ready to draw: the host's fonts loaded, its mode
/// applied and the software renderer attached as the backend. Sessions take turns on one
/// thread, as ImGui's current context is process-wide.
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

  /// Applies `mode` again when the adapter last applied a mode in another context. Adapters
  /// often keep what ApplyMode sets up in globals (a theme with font pointers into the
  /// context's atlas), so after another session drew, those globals describe its context,
  /// which may even be gone. Makes this context current while it applies the mode; call it
  /// before the frame's host code.
  void ReclaimMode(HostAdapter& adapter, const Mode& mode) const;
  [[nodiscard]] render::SoftwareRenderer& Renderer() noexcept { return renderer_; }
  /// Whether a text field of the story had the keyboard in the frame just drawn.
  [[nodiscard]] bool WantsTextInput() const noexcept;

  [[nodiscard]] const char* CopiedText() const noexcept { return scope_.CopiedText(); }

  /// Cursor requested by the last frame, independent of keyboard focus.
  [[nodiscard]] ImGuiMouseCursor RequestedCursor() const noexcept;

 private:
  ImGuiContextScope scope_;  // destroyed last
  render::SoftwareRenderer renderer_;
};

}  // namespace dsb::harness
