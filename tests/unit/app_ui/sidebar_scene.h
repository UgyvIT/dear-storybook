#pragma once

#include <imgui.h>

#include "dsb/core/registry.h"
#include "dsb/services/workbench_service.h"

#include "app_context.h"
#include "app_state.h"
#include "commands.h"
#include "panels/sidebar.h"
#include "story_host.h"
#include "support/scripted_input.h"
#include "theme/tokens.h"
#include "ui_harness.h"

namespace dsb::app_ui::testing {

/// A SidebarPanel over `registry` in a panel as wide as the default sidebar, driven by
/// ScriptedInput, with the rows' screen geometry for clicks.
struct SidebarScene {
  static constexpr int kWidth = 280;
  /// The tree starts below the search box: the window padding, one frame height and the item
  /// spacing.
  static constexpr float kTreeTop = metrics::kWindowPadding + type_size::kBody
                                    + (2.0F * metrics::kFramePadding.y) + metrics::kItemSpacing.y;

  explicit SidebarScene(const Registry& registry, ChromeTheme theme = ChromeTheme::kDark,
                        int height = 400)
      : ui(theme, kWidth, height),
        service(registry, nullptr, services::ProjectConfig{}),
        host(service),
        input(ui.Fixture(), UiHarness::InPanel([this] { panel.Draw(app); })) {}

  /// The centre of row `index`, counted from the first row below the search box.
  [[nodiscard]] static ImVec2 RowCentre(int index) {
    return {static_cast<float>(kWidth) * 0.5F,
            kTreeTop + (metrics::kTreeRowHeight * (static_cast<float>(index) + 0.5F))};
  }

  /// The centre of the favourite star at the right end of story row `index`.
  [[nodiscard]] static ImVec2 StarOf(int index) {
    constexpr float kFromRightEdge = 15.0F;  // the row's padding and half the star
    return {static_cast<float>(kWidth) - metrics::kWindowPadding - kFromRightEdge,
            RowCentre(index).y};
  }

  UiHarness ui;
  services::WorkbenchService service;
  StoryHost host;
  CommandRegistry commands;
  AppState state;
  SidebarPanel panel;
  AppContext app{.state = &state,
                 .service = &service,
                 .story = &host,
                 .commands = &commands,
                 .tokens = &ui.Get()};
  dsb::testing::ScriptedInput input;
};

}  // namespace dsb::app_ui::testing
