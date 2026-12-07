#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/harness/story_session.h"

#include "imgui_assert_trap.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

bool Contains(const std::string& text, std::string_view part) {
  return text.find(part) != std::string::npos;
}

class StorySessionFailureTest : public ::testing::Test {
 protected:
  testing::TestStories stories_;
};

class StorySessionAssertTest : public StorySessionFailureTest {
 protected:
  void SetUp() override {
    if (!ImGuiAssertTrap::Available()) {
      GTEST_SKIP() << "this build uses an ImGui without the replaceable assertion hook";
    }
  }

  // A settled session of the asserting story whose next frame fails its IM_ASSERT.
  std::unique_ptr<StorySession> Asserting() {
    std::unique_ptr<StorySession> session = stories_.Session("test-label--asserting");
    EXPECT_TRUE(session->Settle());
    EXPECT_TRUE(session->ApplyArgsJson(Json{{"lines", 12}}));
    return session;
  }
};

TEST_F(StorySessionAssertTest, TurnsAFailedAssertIntoAnError) {
  const std::unique_ptr<StorySession> session = Asserting();
  const Expected<FrameMetrics> failed = session->Frame();
  ASSERT_FALSE(failed);
  EXPECT_TRUE(Contains(failed.error().message, "at most 9 lines")) << failed.error().message;
  EXPECT_TRUE(Contains(failed.error().context, "test_stories.cpp:")) << failed.error().context;
  ASSERT_FALSE(session->Logs().Entries().empty());
  EXPECT_EQ(session->Logs().Entries().back().source, LogSource::kImGuiAssert);
}

TEST_F(StorySessionAssertTest, StartsAFreshContextAfterAFailedAssert) {
  const std::unique_ptr<StorySession> session = Asserting();
  ASSERT_FALSE(session->Frame());
  EXPECT_TRUE(session->Capture().Empty());
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"lines", 2}}));
  ASSERT_TRUE(session->Settle());
  EXPECT_FALSE(session->Capture().Empty());
}

// ImGui asserts on a texture without an id only when the frame is rasterized, which Capture
// does after the frame. The frame reports it, as any failed assertion, so that the capture
// cannot abort the process.
TEST_F(StorySessionAssertTest, ReportsATextureImGuiDoesNotKnow) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--unknown-texture");
  const Expected<std::vector<FrameMetrics>> settled = session->Settle();
  ASSERT_FALSE(settled);
  EXPECT_TRUE(Contains(settled.error().message, "ImTextureData")) << settled.error().message;
  EXPECT_TRUE(session->Capture().Empty());
}

// A refused change leaves the args as they were: members are applied in turn, and "lines", which
// comes before the bad "text", used to stay applied.
TEST_F(StorySessionFailureTest, LeavesTheArgsAsTheyWereWhenAChangeIsRefused) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "Hi"}}));
  const Json before = describe::ToJson(session->Args().Reflect());
  const Expected<void> refused = session->ApplyArgsJson(Json{{"lines", 3}, {"text", 5}});
  ASSERT_FALSE(refused);
  EXPECT_EQ(refused.error().context, "/text");
  EXPECT_EQ(describe::ToJson(session->Args().Reflect()), before);
}

TEST_F(StorySessionFailureTest, FinishesTheFrameWhenTheStoryThrows) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--throwing");
  ASSERT_TRUE(session->Settle());
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "throw"}}));
  const Expected<FrameMetrics> failed = session->Frame();
  ASSERT_FALSE(failed);
  EXPECT_EQ(failed.error().message, "The story threw: bad text");
  EXPECT_TRUE(session->ContentRect().Empty());  // a frame that fails shows nothing
  EXPECT_TRUE(session->Capture().Empty());
  ASSERT_FALSE(session->Logs().Entries().empty());
  EXPECT_EQ(session->Logs().Entries().back().level, LogLevel::kError);
  EXPECT_EQ(session->Logs().Entries().back().source, LogSource::kStory);

  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "fine"}}));
  EXPECT_TRUE(session->Frame());
  EXPECT_FALSE(session->Capture().Empty());
}

TEST_F(StorySessionFailureTest, SaysWhenTheStoryThrowsSomethingElse) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--throwing");
  ASSERT_TRUE(session->Settle());
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "throw an int"}}));
  const Expected<FrameMetrics> failed = session->Frame();
  ASSERT_FALSE(failed);
  EXPECT_EQ(failed.error().message, "The story threw an exception not derived from std::exception");
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "fine"}}));
  EXPECT_TRUE(session->Frame());  // the next frame draws again
}

TEST_F(StorySessionFailureTest, RepairsStacksTheStoryLeavesUnbalanced) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--unbalanced");
  const Expected<FrameMetrics> metrics = session->Frame();
  ASSERT_TRUE(metrics);
  EXPECT_EQ(metrics->warnings, 1);
  ASSERT_EQ(session->Logs().Entries().size(), 1U);
  EXPECT_EQ(session->Logs().Entries()[0].source, LogSource::kImGuiError);
  EXPECT_TRUE(Contains(session->Logs().Entries()[0].message, "PopID"));
}

}  // namespace
}  // namespace dsb::harness
