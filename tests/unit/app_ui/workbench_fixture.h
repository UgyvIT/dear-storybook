#pragma once

#include <utility>

#include <gtest/gtest.h>

#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/scripted_input.h"
#include "ui_harness.h"
#include "workbench_ui.h"

namespace dsb::app_ui {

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

  testing::UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  WorkbenchUi workbench_;
  dsb::testing::ScriptedInput input_;
};

}  // namespace dsb::app_ui
