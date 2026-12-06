#include <memory>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/harness/story_session.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

class StorySessionEventsTest : public ::testing::Test {
 protected:
  static Json LiveArgs(StorySession& session) { return describe::ToJson(session.Args().Reflect()); }

  testing::TestStories stories_;
};

TEST_F(StorySessionEventsTest, RecordsActionsWithTheirFrameAndTime) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--reporter");
  ASSERT_TRUE(session->Frame());
  ASSERT_TRUE(session->Frame());
  ASSERT_EQ(session->Actions().Entries().size(), 2U);
  const ActionRecord& second = session->Actions().Entries()[1];
  EXPECT_EQ(second.name, "rendered");
  EXPECT_EQ(second.payload, "Hello");
  EXPECT_EQ(second.frame, 1);
  EXPECT_DOUBLE_EQ(second.time, static_cast<double>(1.0F / 60.0F));
}

TEST_F(StorySessionEventsTest, LogsWhatTheStoryLogs) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--reporter");
  ASSERT_TRUE(session->Frame());
  ASSERT_EQ(session->Logs().Entries().size(), 1U);
  EXPECT_EQ(session->Logs().Entries()[0], (LogEntry{.level = LogLevel::kInfo,
                                                    .source = LogSource::kStory,
                                                    .message = "rendered",
                                                    .frame = 0}));
}

// A key event names the key as ImGui reports it. ImGui's Mac behaviour swaps Cmd and Ctrl as a
// backend hands them over, so a context with it must still see Ctrl held, not Super.
TEST_F(StorySessionEventsTest, HandsOverTheKeysAsNamedUnderTheMacBehaviour) {
  for (const char* const text : {"mac", "elsewhere"}) {
    const std::unique_ptr<StorySession> session = stories_.Session("test-label--modifiers");
    ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", text}}));
    ASSERT_TRUE(session->Frame());  // the story takes on the behaviour
    ASSERT_TRUE(session->Frame({.keys = {{.key = ImGuiMod_Ctrl, .down = true},
                                         {.key = ImGuiKey_LeftCtrl, .down = true}}}));
    EXPECT_EQ(session->Actions().Entries().back().payload, "Ctrl LeftCtrl ") << text;
  }
}

TEST_F(StorySessionEventsTest, CountsFramesFromEveryRestart) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->Frame());
  const Expected<FrameMetrics> second = session->Frame();
  ASSERT_TRUE(second);
  EXPECT_EQ(second->frame, 1);
  session->Restart();
  const Expected<FrameMetrics> first = session->Frame();
  ASSERT_TRUE(first);
  EXPECT_EQ(first->frame, 0);
}

TEST_F(StorySessionEventsTest, RestartClearsWidgetStateLogsAndActions) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--counter");
  ASSERT_TRUE(session->Settle());
  EXPECT_EQ(session->Actions().Entries().back().payload, "3");
  session->Restart();
  EXPECT_TRUE(session->Actions().Entries().empty());
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(session->Actions().Entries().back().payload, "1");  // a fresh ImGui context
}

TEST_F(StorySessionEventsTest, RestartKeepsTheArgs) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "Changed"}}));
  session->Restart();
  EXPECT_EQ(LiveArgs(*session)["text"], "Changed");
}

TEST_F(StorySessionEventsTest, ResetsTheArgsToTheStorys) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "Changed"}, {"lines", 3}}));
  session->ResetArgs();
  EXPECT_EQ(LiveArgs(*session), (Json{{"text", "Hello"}, {"lines", 1}}));
}

TEST_F(StorySessionEventsTest, RejectsArgsOfTheWrongType) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--default");
  EXPECT_FALSE(session->ApplyArgsJson(Json{{"lines", "many"}}));
}

TEST_F(StorySessionEventsTest, FeedsMouseInputToTheStory) {
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--button");
  ASSERT_TRUE(session->Settle());
  FrameInput press;
  press.mouse_inside = true;
  press.mouse_x = 20.0F;  // inside the button, which starts at the 16 px padding
  press.mouse_y = 20.0F;
  press.mouse_down[0] = true;
  FrameInput release = press;
  release.mouse_down[0] = false;
  ASSERT_TRUE(session->Frame(press));
  ASSERT_TRUE(session->Frame(press));
  EXPECT_TRUE(session->Actions().Entries().empty());
  ASSERT_TRUE(session->Frame(release));
  ASSERT_EQ(session->Actions().Entries().size(), 1U);
  EXPECT_EQ(session->Actions().Entries()[0].name, "clicked");
}

}  // namespace
}  // namespace dsb::harness
