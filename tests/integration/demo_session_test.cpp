// The demo adapter keeps its theme, with font pointers into the drawing context's atlas, in a
// global: what the workbench does when the Docs tab renders thumbnails between two frames of
// the canvas's story must leave the canvas drawing with its own fonts.

#include <memory>

#include <gtest/gtest.h>

#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/harness/story_session.h"
#include "dsb/services/workbench_service.h"

namespace {

TEST(DemoSession, TheCanvasKeepsDrawingAfterAThumbnailWasRenderedInBetween) {
  const dsb::services::WorkbenchService service(dsb::Registry::Global(), dsb::CreateHostAdapter(),
                                                {});
  dsb::Expected<std::unique_ptr<dsb::harness::StorySession>> canvas =
      service.OpenSession({.story = "layout-card--default"});
  ASSERT_TRUE(canvas) << canvas.error().ToString();
  ASSERT_TRUE((*canvas)->Settle());
  for (int thumbnail = 0; thumbnail < 3; ++thumbnail) {
    const auto rendered = service.Render({.story = "actions-button--all-variants"});
    ASSERT_TRUE(rendered) << rendered.error().ToString();
    const dsb::Expected<dsb::harness::FrameMetrics> frame = (*canvas)->Frame({});
    ASSERT_TRUE(frame) << frame.error().ToString();
    EXPECT_FALSE((*canvas)->Capture().Empty());
  }
}

}  // namespace
