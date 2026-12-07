#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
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

// The Ctrl and Super keys the Modifiers story sees held once `keys` went down, with ImGui's Mac
// behaviour when `text` is "mac".
std::string HeldAfter(const testing::TestStories& stories, const char* text,
                      std::vector<KeyEvent> keys) {
  const std::unique_ptr<StorySession> session = stories.Session("test-label--modifiers");
  if (!session->ApplyArgsJson(Json{{"text", text}}) || !session->Frame()  // takes it on
      || !session->Frame({.keys = std::move(keys)})) {
    return "the story failed";
  }
  return session->Actions().Entries().back().payload;
}

// A key event names the key as ImGui reports it. ImGui's Mac behaviour swaps Cmd and Ctrl as a
// backend hands them over, so a context with it must still see Ctrl held, not Super.
TEST_F(StorySessionEventsTest, HandsOverTheKeysAsNamedUnderTheMacBehaviour) {
  const std::vector<KeyEvent> ctrl{{.key = ImGuiMod_Ctrl, .down = true},
                                   {.key = ImGuiKey_LeftCtrl, .down = true},
                                   {.key = ImGuiKey_RightCtrl, .down = true}};
  const std::vector<KeyEvent> super{{.key = ImGuiMod_Super, .down = true},
                                    {.key = ImGuiKey_LeftSuper, .down = true},
                                    {.key = ImGuiKey_RightSuper, .down = true}};
  for (const char* const text : {"mac", "elsewhere"}) {
    EXPECT_EQ(HeldAfter(stories_, text, ctrl), "Ctrl LeftCtrl RightCtrl ") << text;
    EXPECT_EQ(HeldAfter(stories_, text, super), "Super LeftSuper RightSuper ") << text;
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

struct FieldProps {};

template <class V>
void Describe(FieldProps& /*props*/, V& /*v*/) {}

// A text field that takes the keyboard as soon as it shows.
void DrawField(FieldProps& /*props*/, Ctx& /*ctx*/) {
  static std::array<char, 16> text{};
  if (ImGui::IsWindowAppearing()) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::InputText("##field", text.data(), text.size());
}

TEST_F(StorySessionEventsTest, SaysWhetherAFieldOfTheStoryHasTheKeyboard) {
  const std::unique_ptr<StorySession> label = stories_.Session("test-label--default");
  ASSERT_TRUE(label->Frame());
  EXPECT_FALSE(label->WantsTextInput());

  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<FieldProps> field{.title = "Test/Field", .render = DrawField};
  }
  Expected<std::unique_ptr<StorySession>> session =
      StorySession::Create(*registry.FindStory("test-field--default"), {});
  ASSERT_TRUE(session);
  StorySession& typing = **session;
  EXPECT_FALSE(typing.WantsTextInput()) << "before the first frame";
  ASSERT_TRUE(typing.Frame());
  ASSERT_TRUE(typing.Frame());
  EXPECT_TRUE(typing.WantsTextInput());
  typing.Restart();
  EXPECT_FALSE(typing.WantsTextInput()) << "a new context, nothing drawn yet";
}

}  // namespace
}  // namespace dsb::harness
