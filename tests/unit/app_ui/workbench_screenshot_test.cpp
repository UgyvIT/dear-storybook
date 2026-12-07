#include "dsb/app_ui/workbench_screenshot.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/services/workbench_service.h"

#include "support/expected_access.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"

namespace dsb::app_ui {
namespace {

class WorkbenchScreenshotTest : public ::testing::Test {
 protected:
  WorkbenchScreenshotTest() : service_(stories_.Get(), nullptr, services::ProjectConfig{}) {}

  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
};

TEST_F(WorkbenchScreenshotTest, DrawsTheWorkbenchWithoutAWindow) {
  const Expected<Image> image = RenderWorkbenchScreenshot(
      service_, {.workbench = {.story = "display-status-badge--long-text"},
                 .size = {.width = 1024, .height = 640},
                 .light = true});
  ASSERT_TRUE(image) << image.error().ToString();
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/workbench_screenshot_light.png", *image));
}

TEST_F(WorkbenchScreenshotTest, LeavesTheCallersContextCurrent) {
  ImGuiContext* mine = ImGui::CreateContext();
  ImGui::SetCurrentContext(mine);
  const Expected<Image> image =
      RenderWorkbenchScreenshot(service_, {.size = {.width = 320, .height = 200}, .frames = 2});
  EXPECT_TRUE(image);
  EXPECT_EQ(ImGui::GetCurrentContext(), mine);
  ImGui::DestroyContext(mine);
}

TEST_F(WorkbenchScreenshotTest, RejectsImpossibleOptions) {
  EXPECT_EQ(
      testing::ErrorOf(RenderWorkbenchScreenshot(service_, {.size = {.width = 0, .height = 600}}))
          .code,
      ErrorCode::kInvalidArgument);
  EXPECT_EQ(testing::ErrorOf(RenderWorkbenchScreenshot(service_, {.scale = 9.0F})).code,
            ErrorCode::kInvalidArgument);
  EXPECT_EQ(testing::ErrorOf(RenderWorkbenchScreenshot(service_, {.frames = 0})).code,
            ErrorCode::kInvalidArgument);
}

}  // namespace
}  // namespace dsb::app_ui
