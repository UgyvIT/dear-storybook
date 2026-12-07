#include "dsb/harness/story_session.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/image/image.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

constexpr Rgba8 kDarkSurface{.r = 0x17, .g = 0x17, .b = 0x17, .a = 255};
constexpr Rgba8 kDarkSunken{.r = 0x0C, .g = 0x0C, .b = 0x0C, .a = 255};

SessionConfig FixedViewport(int width, int height, int scale_percent = 100) {
  SessionConfig config;
  config.mode.viewport = Viewport{.width = width, .height = height};
  config.mode.scale_percent = scale_percent;
  return config;
}

class StorySessionTest : public ::testing::Test {
 protected:
  // A settled session of `id`; fails the test if settling fails.
  std::unique_ptr<StorySession> Settled(std::string_view id, const SessionConfig& config = {}) {
    std::unique_ptr<StorySession> session = stories_.Session(id, config);
    const Expected<std::vector<FrameMetrics>> settled = session->Settle();
    EXPECT_TRUE(settled) << (settled ? "" : settled.error().message);
    return session;
  }

  testing::TestStories stories_;
};

TEST_F(StorySessionTest, CapturesNothingBeforeAnAutoSizedWindowHasMeasuredItself) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->Frame());
  EXPECT_TRUE(session->ContentRect().Empty());
  EXPECT_TRUE(session->Capture().Empty());
}

TEST_F(StorySessionTest, FitsTheCaptureToTheStoryAndItsPaddingAfterWarmUp) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Rect content = session->ContentRect();
  EXPECT_EQ(content.x, 0);
  EXPECT_EQ(content.y, 0);
  EXPECT_GT(content.width, 2 * 16);
  EXPECT_LT(content.width, 120);
  const Image& image = session->Capture();
  EXPECT_EQ(image.Width(), content.width);
  EXPECT_EQ(image.Height(), content.height);
}

TEST_F(StorySessionTest, KeepsTheContentRectOnceSettled) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Rect settled = session->ContentRect();
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(session->ContentRect(), settled);
}

TEST_F(StorySessionTest, GrowsWithItsContent) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const int one_line = session->ContentRect().height;
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"lines", 4}}));
  ASSERT_TRUE(session->Settle());
  EXPECT_GT(session->ContentRect().height, one_line + 40);
}

TEST_F(StorySessionTest, UsesTheWholeViewportWhenItIsFixed) {
  const std::unique_ptr<StorySession> session =
      Settled("test-label--default", FixedViewport(200, 100));
  EXPECT_EQ(session->Canvas(), (Rect{.x = 0, .y = 0, .width = 200, .height = 100}));
  EXPECT_EQ(session->ContentRect(), session->Canvas());
  EXPECT_EQ(session->Capture().Width(), 200);
  EXPECT_EQ(session->Capture().Height(), 100);
}

TEST_F(StorySessionTest, ScalesTheCanvas) {
  const std::unique_ptr<StorySession> session =
      Settled("test-label--default", FixedViewport(200, 100, 200));
  EXPECT_EQ(session->Capture().Width(), 400);
  EXPECT_EQ(session->Capture().Height(), 200);
}

TEST_F(StorySessionTest, DrawsDenserWithoutChangingTheLayout) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Rect layout = session->ContentRect();
  const Expected<FrameMetrics> plain = session->Frame();
  ASSERT_TRUE(plain);
  const Expected<FrameMetrics> dense = session->Frame({.pixel_density = 2.0F});
  ASSERT_TRUE(dense);
  EXPECT_EQ(session->ContentRect(), layout);
  EXPECT_EQ(dense->vertices, plain->vertices);
  EXPECT_EQ(session->Capture().Width(), 2 * layout.width);
  EXPECT_EQ(session->Capture().Height(), 2 * layout.height);
}

TEST_F(StorySessionTest, LimitsThePixelDensity) {
  const std::unique_ptr<StorySession> session =
      Settled("test-label--default", FixedViewport(200, 100));
  ASSERT_TRUE(session->Frame({.pixel_density = 16.0F}));
  EXPECT_EQ(session->Capture().Width(), static_cast<int>(200 * kMaxPixelDensity));
  ASSERT_TRUE(session->Frame({.pixel_density = 0.25F}));
  EXPECT_EQ(session->Capture().Width(), 200);
}

// An image is at most kMaxImageExtent wide: a wide canvas is drawn only as dense as fits, not
// into an empty capture. A density that is not a number counts as 1.
TEST_F(StorySessionTest, DrawsAWideCanvasOnlyAsDenseAsAnImageCanHold) {
  const std::unique_ptr<StorySession> session =
      Settled("test-label--default", FixedViewport(5000, 100));
  ASSERT_TRUE(session->Frame({.pixel_density = kMaxPixelDensity}));
  EXPECT_EQ(session->Capture().Width(), kMaxImageExtent);
  ASSERT_TRUE(session->Frame({.pixel_density = std::numeric_limits<float>::quiet_NaN()}));
  EXPECT_EQ(session->Capture().Width(), 5000);
}

// A frame without a usable time step counts as 1/60 s on the story's clock, as on ImGui's.
TEST_F(StorySessionTest, AdvancesTheStorysClockByTheStepItUses) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--reporter");
  for (const float step : {0.0F, -1.0F, std::numeric_limits<float>::quiet_NaN()}) {
    ASSERT_TRUE(session->Frame({.delta_time = step}));
  }
  ASSERT_TRUE(session->Frame());
  ASSERT_FALSE(session->Actions().Entries().empty());
  EXPECT_NEAR(session->Actions().Entries().back().time, 3.0 / 60.0, 1e-6);
}

// An auto-sized window measures itself, hidden, in its first frame: settling takes two frames
// at least, however few it is asked for, or the capture would be empty.
TEST_F(StorySessionTest, SettlesInTwoFramesAtLeast) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->Settle({.warmup_frames = 1}));
  EXPECT_FALSE(session->Capture().Empty());
}

// The long settling step comes after the first frame, which starts what a story times from its
// first frame; settled on that frame, such an animation saw two frames' time pass, not 10 s.
TEST_F(StorySessionTest, SettlesWhatTheFirstFrameStarts) {
  const std::unique_ptr<StorySession> session = Settled("test-label--fade-in");
  EXPECT_EQ(testing::LastActionPayload(*session), "10");
}

// A child window cut off by its parent counts only as far as it shows: the rest would add a
// blank band below the story, as long as the part cut off.
TEST_F(StorySessionTest, CapturesAChildWindowOnlyAsFarAsItShows) {
  const std::unique_ptr<StorySession> session = Settled("test-label--card-list");
  const Rect one_card = session->ContentRect();
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"lines", 3}}));
  ASSERT_TRUE(session->Settle());
  EXPECT_EQ(session->ContentRect(), one_card);
}

TEST_F(StorySessionTest, IncludesPopupsInTheCapture) {
  const std::unique_ptr<StorySession> session = Settled("test-label--tooltip");
  const Rect content = session->ContentRect();
  EXPECT_EQ(content.x, 0);
  EXPECT_GT(content.Right(), 300 + 16);
  EXPECT_GT(content.Bottom(), 200 + 16);
}

TEST_F(StorySessionTest, HonoursTheContainerWidth) {
  const std::unique_ptr<StorySession> session = Settled("test-card--default");
  EXPECT_EQ(session->ContentRect().width, 240 + (2 * 16));
}

TEST_F(StorySessionTest, ClearsTheCanvasWithTheBackgroundZone) {
  EXPECT_EQ(Settled("test-label--default")->Capture().At(0, 0), kDarkSurface);
  EXPECT_EQ(Settled("test-card--default")->Capture().At(0, 0), kDarkSunken);  // its decorator
  SessionConfig surface;
  surface.background = "surface";
  EXPECT_EQ(Settled("test-card--default", surface)->Capture().At(0, 0), kDarkSurface);
}

TEST_F(StorySessionTest, LeavesATransparentBackgroundTransparent) {
  SessionConfig config;
  config.background = "transparent";
  const std::unique_ptr<StorySession> session = Settled("test-label--default", config);
  const Image& image = session->Capture();
  EXPECT_EQ(image.At(0, 0).a, 0);
  // The glyphs keep the text colour (#EDEDED) at any coverage: the capture is unpremultiplied.
  const Rgba8 glyph = std::ranges::max(image.Pixels(), {}, &Rgba8::a);
  EXPECT_GT(glyph.a, 200);
  EXPECT_NEAR(glyph.r, 0xED, 2);
  EXPECT_NEAR(glyph.g, 0xED, 2);
  EXPECT_NEAR(glyph.b, 0xED, 2);
}

TEST_F(StorySessionTest, DrawsIdenticallyInEverySession) {
  const Image first = Settled("test-label--default")->Capture();
  const Image second = Settled("test-label--default")->Capture();
  EXPECT_FALSE(first.Empty());
  EXPECT_EQ(first, second);
}

TEST_F(StorySessionTest, ReportsTheSizeOfTheDrawData) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Expected<FrameMetrics> metrics = session->Frame();
  ASSERT_TRUE(metrics);
  EXPECT_GT(metrics->vertices, 0);
  EXPECT_GT(metrics->indices, metrics->vertices);
  EXPECT_GE(metrics->draw_lists, 1);
  EXPECT_GE(metrics->draw_commands, 1);
  EXPECT_EQ(metrics->warnings, 0);
}

// The workbench draws a story at the display's rate; a frame that changes nothing keeps the
// picture instead of rasterizing it again.
TEST_F(StorySessionTest, KeepsThePictureWhileNothingChanges) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Image first = session->Capture();
  const std::uint64_t version = session->CaptureVersion();
  EXPECT_NE(version, 0U);
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(session->Capture(), first);
  EXPECT_EQ(session->CaptureVersion(), version);
}

TEST_F(StorySessionTest, RasterizesAgainWhenTheFrameChanges) {
  const std::unique_ptr<StorySession> session = Settled("test-label--default");
  const Image first = session->Capture();
  const std::uint64_t version = session->CaptureVersion();
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "Hellx"}}));
  ASSERT_TRUE(session->Frame());
  EXPECT_NE(session->Capture(), first);
  EXPECT_NE(session->CaptureVersion(), version);
}

TEST_F(StorySessionTest, NamesEveryPictureUniquely) {
  const std::unique_ptr<StorySession> first = Settled("test-label--default");
  const std::unique_ptr<StorySession> second = Settled("test-label--default");
  static_cast<void>(first->Capture());
  static_cast<void>(second->Capture());
  EXPECT_NE(first->CaptureVersion(), second->CaptureVersion());
  const std::uint64_t before_restart = first->CaptureVersion();
  first->Restart();
  EXPECT_EQ(first->CaptureVersion(), 0U);
  ASSERT_TRUE(first->Settle());
  static_cast<void>(first->Capture());
  EXPECT_NE(first->CaptureVersion(), before_restart);
}

TEST_F(StorySessionTest, RejectsAModeTheHostDoesNotOffer) {
  SessionConfig config;
  config.mode.theme = "sepia";
  const Expected<std::unique_ptr<StorySession>> session =
      StorySession::Create(stories_.Story("test-label--default"), config);
  ASSERT_FALSE(session);
  EXPECT_NE(session.error().message.find("sepia"), std::string::npos) << session.error().message;
}

}  // namespace
}  // namespace dsb::harness
