#pragma once

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/controls/controls.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/imgui_fixture.h"
#include "support/scripted_input.h"

namespace dsb::controls::testing {

/// The Tab stops of sample::BadgeProps's controls, from the top of the panel: text, tone
/// (combo), filled, maxWidth (slider), count (slider), limit (drag), ratio (slider, step 0.05),
/// note, tooltip (text, then its options button). "Reset all" follows once anything differs,
/// and a modified field's reset button comes just before its editor.
struct BadgeTab {
  static constexpr int kText = 1;
  static constexpr int kTone = 2;
  static constexpr int kFilled = 3;
  static constexpr int kMaxWidth = 4;
  static constexpr int kCount = 5;
  static constexpr int kLimit = 6;
  static constexpr int kRatio = 7;
  static constexpr int kNote = 8;
  static constexpr int kTooltip = 9;
  static constexpr int kTooltipOptions = 10;
};

/// The display, and the panel window filling it.
struct PanelSize {
  int width = 400;
  int height = 480;
};

/// One props instance edited through DrawControls in a headless ImGui context: a panel window
/// filling the display, the props reflected with their buffers, the defaults to compare with.
/// Like the workbench, it applies what the controls only return: a structural edit (reset,
/// then the new args) and "Reset all".
template <class Props>
class ControlsHarness {
 public:
  explicit ControlsHarness(const ControlsOptions& options = {}, PanelSize size = {})
      : options_(options), size_(size) {}

  [[nodiscard]] dsb::testing::ScriptedInput& Input() { return input_; }
  [[nodiscard]] Props& Value() { return props_; }
  [[nodiscard]] describe::ArgBuffers& Buffers() { return buffers_; }
  [[nodiscard]] describe::FieldTree& Tree() { return tree_; }
  [[nodiscard]] dsb::testing::ImGuiFixture& Fixture() { return fixture_; }
  /// The frames in which DrawControls reported a value change.
  [[nodiscard]] int ChangedFrames() const { return changed_frames_; }
  [[nodiscard]] int StructuralEdits() const { return structural_edits_; }
  [[nodiscard]] int ResetAlls() const { return reset_alls_; }
  /// Where the controls ended, from the top of the panel.
  [[nodiscard]] float ContentHeight() const { return content_height_; }

 private:
  static constexpr auto kPanelFlags =
      static_cast<ImGuiWindowFlags>(static_cast<unsigned>(ImGuiWindowFlags_NoDecoration)
                                    | static_cast<unsigned>(ImGuiWindowFlags_NoSavedSettings));

  void Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(
        ImVec2(static_cast<float>(size_.width), static_cast<float>(size_.height)));
    ImGui::Begin("Controls", nullptr, kPanelFlags);
    ControlsResult result = DrawControls(tree_, defaults_tree_, buffers_, options_);
    content_height_ = ImGui::GetCursorPosY();
    ImGui::End();
    changed_frames_ += result.changed ? 1 : 0;
    if (result.structural_edit) {
      ++structural_edits_;
      Apply(*result.structural_edit);
    }
    if (result.reset_all) {
      ++reset_alls_;
      Reset();
    }
  }

  void Reset() {
    props_ = Props{};
    buffers_.Clear();
    tree_ = describe::Reflect(props_, buffers_);
  }

  void Apply(const Json& args) {
    Reset();
    const Expected<void> applied =
        describe::ApplyJson(tree_, args, buffers_, describe::ReadOnly::kSet);
    if (!applied) {
      ADD_FAILURE() << "The structural edit did not apply: " << applied.error().message;
    }
  }

  ControlsOptions options_;
  PanelSize size_;
  Props props_{};
  Props defaults_{};
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
  describe::FieldTree defaults_tree_ = describe::Reflect(defaults_);
  dsb::testing::ImGuiFixture fixture_{size_.width, size_.height};
  dsb::testing::ScriptedInput input_{fixture_, [this] { Draw(); }};
  int changed_frames_ = 0;
  int structural_edits_ = 0;
  int reset_alls_ = 0;
  float content_height_ = 0.0F;
};

}  // namespace dsb::controls::testing
