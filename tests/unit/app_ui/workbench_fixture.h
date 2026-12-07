#pragma once

#include <array>
#include <utility>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
#include "dsb/image/image.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/scripted_input.h"
#include "ui_harness.h"
#include "workbench_ui.h"

namespace dsb::app_ui {

/// The props of Inputs/Note: none.
struct NoteProps {};

template <class V>
void Describe(NoteProps& /*props*/, V& /*v*/) {}

/// The whole workbench over the fixture storybook (Display/Status badge: Default, Warning, Long
/// text; Layout/Card: Default), in a 1280 x 800 window unless a test asks for another size.
class WorkbenchUiTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit WorkbenchUiTest(WorkbenchOptions options = {.deterministic = true}, int width = 1280,
                           int height = 800, float content_scale = 1.0F)
      : ui_(ChromeTheme::kDark, width, height),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        workbench_(service_, std::move(options)),
        input_(ui_.Fixture(), [this] { workbench_.Frame(); }) {
    workbench_.Setup(content_scale);
  }

  /// Adds Inputs/Note (inputs-note--default): a text field of its own, 240 x 120 pixels, so the
  /// middle of the canvas lands on it.
  void AddNoteStory() {
    const ScopedRegistrationTarget target(stories_.Edit());
    const Component<NoteProps> note{
        .title = "Inputs/Note", .render = [](NoteProps& /*props*/, Ctx& /*ctx*/) {
          static std::array<char, 64> text{};
          ImGui::InputTextMultiline("##note", text.data(), text.size(), ImVec2(240.0F, 120.0F));
        }};
  }

  /// The last frame over the app background of the workbench's own theme, which a test may have
  /// changed from the harness's dark one.
  [[nodiscard]] Image Rendered() { return ui_.Render(workbench_.State().chrome_theme); }

  testing::UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  WorkbenchUi workbench_;
  dsb::testing::ScriptedInput input_;
};

}  // namespace dsb::app_ui
