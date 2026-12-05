#pragma once

#include <utility>

#include "dsb/services/workbench_service.h"

#include "app_context.h"
#include "app_state.h"
#include "commands.h"
#include "story_host.h"
#include "support/fixture_storybook.h"
#include "support/scripted_input.h"
#include "theme/tokens.h"
#include "ui_harness.h"

namespace dsb::app_ui::testing {

/// A panel of type `P` over the fixture storybook (see FixtureStorybook) in a `width` x
/// `height` window, driven by ScriptedInput. Every frame steps the live story before the panel
/// draws, as the workbench does once per frame; a test turns `ticking` off to freeze what the
/// story has reported while it clicks.
template <class P>
struct PanelScene {
  template <class... PanelArgs>
  PanelScene(ChromeTheme theme, int width, int height, PanelArgs&&... panel_args)
      : ui(theme, width, height),
        service(stories.Get(), nullptr, services::ProjectConfig{}),
        host(service),
        panel(std::forward<PanelArgs>(panel_args)...),
        input(ui.Fixture(), UiHarness::InPanel([this] {
                if (ticking) {
                  host.Tick({});
                }
                panel.Draw(app);
              })) {}

  /// Opens a story and runs `frames` frames of it.
  void Open(const services::SessionParams& params, int frames = 3) {
    host.Open(params);
    input.Frames(frames);
  }

  UiHarness ui;
  dsb::testing::FixtureStorybook stories;
  services::WorkbenchService service;
  StoryHost host;
  CommandRegistry commands;
  AppState state;
  P panel;
  AppContext app{.state = &state,
                 .service = &service,
                 .story = &host,
                 .commands = &commands,
                 .tokens = &ui.Get()};
  bool ticking = true;
  dsb::testing::ScriptedInput input;
};

}  // namespace dsb::app_ui::testing
