#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"
#include "dsb/harness/story_session.h"

#include "support/found.h"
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
  return testing::LastActionPayload(*session);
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
  EXPECT_EQ(testing::LastActionPayload(*session), "3");
  session->Restart();
  EXPECT_TRUE(session->Actions().Entries().empty());
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(testing::LastActionPayload(*session), "1");  // a fresh ImGui context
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

// A text field that takes the keyboard as soon as it shows, and reports what it holds as "typed"
// when that changes.
void DrawField(FieldProps& /*props*/, Ctx& ctx) {
  static std::array<char, 16> text{};
  if (ImGui::IsWindowAppearing()) {
    text = {};
    ImGui::SetKeyboardFocusHere();
  }
  if (ImGui::InputText("##field", text.data(), text.size())) {
    ctx.Action("typed", text.data());
  }
}

// A list 400 px tall in a child window 100 px tall, at the 16 px padding; reports how far it is
// scrolled as "scrolled", every frame.
void DrawScroller(FieldProps& /*props*/, Ctx& ctx) {
  ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  ImGui::BeginChild("list", ImVec2(160.0F, 100.0F));
  ImGui::Dummy(ImVec2(140.0F, 400.0F));
  ctx.Action("scrolled", std::to_string(static_cast<int>(ImGui::GetScrollY())));
  ImGui::EndChild();
}

// Asks for the hand cursor, takes the keyboard, copies "secret" and then fails.
void DrawFailing(FieldProps& /*props*/, Ctx& /*ctx*/) {
  ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  static std::array<char, 8> text{};
  ImGui::SetKeyboardFocusHere();
  ImGui::InputText("##field", text.data(), text.size());
  ImGui::SetClipboardText("secret");
  throw std::runtime_error("fails after asking");
}

// The stories above, in a registry of their own.
class StorySessionInputTest : public StorySessionEventsTest {
 protected:
  StorySessionInputTest() {
    const ScopedRegistrationTarget target(registry_);
    const Component<FieldProps> field{.title = "Test/Field", .render = DrawField};
    const Component<FieldProps> scroller{.title = "Test/Scroller", .render = DrawScroller};
    const Component<FieldProps> failing{.title = "Test/Failing", .render = DrawFailing};
  }

  [[nodiscard]] std::unique_ptr<StorySession> Session(std::string_view id) const {
    Expected<std::unique_ptr<StorySession>> session = StorySession::Create(
        dsb::testing::Found(registry_.FindStory(id), "story " + std::string(id)), {});
    return session ? std::move(session).value() : nullptr;
  }

  Registry registry_;
};

TEST_F(StorySessionInputTest, ReportsThePrivateCursorUntilRestart) {
  const auto session = Session("test-scroller--default");
  ASSERT_NE(session, nullptr);
  EXPECT_EQ(session->RequestedCursor(), ImGuiMouseCursor_Arrow);
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(session->RequestedCursor(), ImGuiMouseCursor_Hand);
  session->Restart();
  EXPECT_EQ(session->RequestedCursor(), ImGuiMouseCursor_Arrow);
}

TEST_F(StorySessionInputTest, AFailedFrameAsksForNothing) {
  const auto session = Session("test-failing--default");
  ASSERT_NE(session, nullptr);
  for (int frame = 0; frame < 2; ++frame) {  // the keyboard request shows a frame later
    EXPECT_FALSE(session->Frame());
    EXPECT_EQ(session->RequestedCursor(), ImGuiMouseCursor_Arrow);
    EXPECT_EQ(session->CopiedText(), nullptr);
    EXPECT_FALSE(session->WantsTextInput());
  }
}

TEST_F(StorySessionInputTest, SaysWhetherAFieldOfTheStoryHasTheKeyboard) {
  const std::unique_ptr<StorySession> label = stories_.Session("test-label--default");
  ASSERT_TRUE(label->Frame());
  EXPECT_FALSE(label->WantsTextInput());

  const std::unique_ptr<StorySession> typing = Session("test-field--default");
  ASSERT_NE(typing, nullptr);
  EXPECT_FALSE(typing->WantsTextInput()) << "before the first frame";
  ASSERT_TRUE(typing->Frame());
  ASSERT_TRUE(typing->Frame());
  EXPECT_TRUE(typing->WantsTextInput());
  typing->Restart();
  EXPECT_FALSE(typing->WantsTextInput()) << "a new context, nothing drawn yet";
}

TEST_F(StorySessionInputTest, ReportsOnlyFreshCopiesEvenWhenTheTextIsUnchanged) {
  const auto session = Session("test-field--default");
  ASSERT_NE(session, nullptr);
  EXPECT_EQ(session->CopiedText(), nullptr);
  ASSERT_TRUE(session->Settle());
  ASSERT_TRUE(session->Frame({.text = "12345,67"}));
  ASSERT_TRUE(session->Frame({.keys = {{ImGuiMod_Ctrl, true}, {ImGuiKey_A, true}}}));
  ASSERT_TRUE(session->Frame({.keys = {{ImGuiKey_A, false}}}));
  for (int repeat = 0; repeat < 2; ++repeat) {
    ASSERT_TRUE(session->Frame({.keys = {{ImGuiKey_C, true}}}));
    EXPECT_STREQ(session->CopiedText(), "12345,67");
    ASSERT_TRUE(session->Frame({.keys = {{ImGuiKey_C, false}}}));
    EXPECT_EQ(session->CopiedText(), nullptr);
  }
  session->Restart();
  EXPECT_EQ(session->CopiedText(), nullptr);
}

TEST_F(StorySessionInputTest, FeedsTypedTextToTheStory) {
  const std::unique_ptr<StorySession> session = Session("test-field--default");
  ASSERT_NE(session, nullptr);
  ASSERT_TRUE(session->Frame());
  ASSERT_TRUE(session->Frame());
  ASSERT_TRUE(session->Frame({.text = "5 €"}));
  ASSERT_TRUE(session->Frame());
  EXPECT_EQ(testing::LastActionPayload(*session), "5 €");
}

TEST_F(StorySessionInputTest, FeedsTheWheelToTheStory) {
  const std::unique_ptr<StorySession> session = Session("test-scroller--default");
  ASSERT_NE(session, nullptr);
  FrameInput over{.mouse_inside = true, .mouse_x = 60.0F, .mouse_y = 60.0F};  // over the list
  ASSERT_TRUE(session->Frame(over));
  ASSERT_TRUE(session->Frame(over));
  ASSERT_EQ(testing::LastActionPayload(*session), "0");  // logged, so the payload below is a number
  over.wheel_y = -1.0F;                                  // down
  ASSERT_TRUE(session->Frame(over));
  over.wheel_y = 0.0F;
  ASSERT_TRUE(session->Frame(over));
  EXPECT_GT(std::stoi(testing::LastActionPayload(*session)), 0);
}

}  // namespace
}  // namespace dsb::harness
