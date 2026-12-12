#pragma once

#include <algorithm>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/services/workbench_service.h"

#include "panels/canvas_panel.h"
#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {

// The canvas, edgeless as the workbench draws it, over the fixture storybook.
class CanvasPanelTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit CanvasPanelTest(ChromeTheme theme = ChromeTheme::kDark)
      : ui_(theme, 480, 320),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        host_(service_),
        input_(ui_.Fixture(), [this] { DrawFrame(); }) {}

  void DrawFrame() {
    if (!shown_) {  // a tab beside the canvas picked: the story steps on unseen
      taken_ = panel_.TakeInput();
      host_.Tick(taken_);
      return;
    }
    state_.over_story = false;  // as the workbench clears it before the canvas draws
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2());
    testing::UiHarness::InPanel([this] {
      AppContext app{.state = &state_,
                     .service = &service_,
                     .story = &host_,
                     .commands = &commands_,
                     .tokens = &ui_.Get()};
      panel_.Draw(app);
    })();
    ImGui::PopStyleVar();
    taken_ = panel_.TakeInput();
    host_.Tick(taken_);
    CanvasPanel::ApplyStoryRequests(AppContext{.state = &state_, .story = &host_});
  }

  // Whether the last frame handed the story `key` going down (or up).
  [[nodiscard]] bool Handed(ImGuiKey key, bool down) const {
    return std::ranges::any_of(taken_.keys, [&](const harness::KeyEvent& event) {
      return event.key == key && event.down == down;
    });
  }

  void Open(const services::SessionParams& params) {
    host_.Open(params);
    input_.Frames(3);
  }

  testing::UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  StoryHost host_;
  AppState state_;
  CommandRegistry commands_;
  CanvasPanel panel_;
  bool shown_ = true;
  harness::FrameInput taken_;
  dsb::testing::ScriptedInput input_;
};

}  // namespace dsb::app_ui
