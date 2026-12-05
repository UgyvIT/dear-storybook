// The Sidebar panel in both chrome themes: browsing with favourites, recents, a selected and a
// hovered story; a search with its highlights; and the empty storybook.

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/core/registry.h"

#include "sidebar_scene.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"

namespace dsb::app_ui {
namespace {

using testing::SidebarScene;

class SidebarGolden : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  [[nodiscard]] static std::string Golden(std::string_view scene) {
    return "app_ui/sidebar_" + std::string(scene) + "_" + std::string(ChromeThemeName(GetParam()))
           + ".png";
  }

  dsb::testing::FixtureStorybook stories_;
};

TEST_P(SidebarGolden, Browsing) {
  SidebarScene scene(stories_.Get(), GetParam(), 380);
  scene.state.favourites = {"display-status-badge--warning"};
  scene.state.recents = {"display-status-badge--long-text", "layout-card--default"};
  scene.state.selected_story_id = "display-status-badge--warning";
  scene.input.Frames(2);
  // Favourites (2 rows) and Recent (3) above Display, Status badge, Default, Warning, Long text.
  scene.input.MoveMouse(SidebarScene::RowCentre(9));
  scene.input.Frames(2);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(Golden("browse"), scene.ui.Render()));
}

TEST_P(SidebarGolden, Searching) {
  SidebarScene scene(stories_.Get(), GetParam(), 280);
  scene.state.search = "de";
  scene.input.Frames(3);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(Golden("search"), scene.ui.Render()));
}

TEST_P(SidebarGolden, WithoutStories) {
  const Registry empty{};
  SidebarScene scene(empty, GetParam(), 320);
  scene.input.Frames(3);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(Golden("empty"), scene.ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, SidebarGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
