#pragma once

#include <imgui.h>

#include "dsb/controls/controls.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/reflector.h"

#include "support/imgui_fixture.h"
#include "support/scripted_input.h"

namespace dsb::controls::testing {

inline constexpr int kPanelWidth = 400;
inline constexpr int kPanelHeight = 480;

/// One props instance edited through DrawControls in a headless ImGui context: a panel window
/// filling the display, the props reflected with their buffers, the defaults to compare with.
template <class Props>
class ControlsHarness {
 public:
  explicit ControlsHarness(const ControlsOptions& options = {}) : options_(options) {}

  [[nodiscard]] dsb::testing::ScriptedInput& Input() { return input_; }
  [[nodiscard]] Props& Value() { return props_; }
  [[nodiscard]] describe::ArgBuffers& Buffers() { return buffers_; }
  [[nodiscard]] describe::FieldTree& Tree() { return tree_; }
  /// The frames in which DrawControls reported a change.
  [[nodiscard]] int ChangedFrames() const { return changed_frames_; }
  /// Where the controls ended, from the top of the panel.
  [[nodiscard]] float ContentHeight() const { return content_height_; }
  [[nodiscard]] dsb::testing::ImGuiFixture& Fixture() { return fixture_; }

 private:
  static constexpr auto kPanelFlags =
      static_cast<ImGuiWindowFlags>(static_cast<unsigned>(ImGuiWindowFlags_NoDecoration)
                                    | static_cast<unsigned>(ImGuiWindowFlags_NoSavedSettings));

  void Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(
        ImVec2(static_cast<float>(kPanelWidth), static_cast<float>(kPanelHeight)));
    ImGui::Begin("Controls", nullptr, kPanelFlags);
    const ControlsResult result = DrawControls(tree_, defaults_tree_, buffers_, options_);
    changed_frames_ += result.changed ? 1 : 0;
    content_height_ = ImGui::GetCursorPosY();
    ImGui::End();
  }

  ControlsOptions options_;
  Props props_{};
  Props defaults_{};
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
  describe::FieldTree defaults_tree_ = describe::Reflect(defaults_);
  dsb::testing::ImGuiFixture fixture_{kPanelWidth, kPanelHeight};
  dsb::testing::ScriptedInput input_{fixture_, [this] { Draw(); }};
  int changed_frames_ = 0;
  float content_height_ = 0.0F;
};

}  // namespace dsb::controls::testing
