// One successful host start owns the matching release, even when the story fails.

#include <stdexcept>

#include <gtest/gtest.h>
#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/core/component.h"
#include "dsb/core/host_adapter.h"
#include "dsb/describe/json_codec.h"
#include "dsb/harness/story_session.h"

#include "imgui_assert_trap.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

class FrameAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  void BeginFrame(float /*dt*/) override {
    if (fail_start) {
      throw std::runtime_error("start failed");
    }
    active = ImGui::GetCurrentContext();
    ++started;
  }
  void EndFrame() noexcept override {
    same_context = same_context && active != nullptr && active == ImGui::GetCurrentContext();
    active = nullptr;
    ++ended;
  }

  bool fail_start = false;
  bool same_context = true;
  ImGuiContext* active = nullptr;
  int started = 0;
  int ended = 0;
};

class StoryFrameHooks : public ::testing::Test {
 protected:
  void ExpectReleased(int count) const {
    EXPECT_TRUE(adapter_.same_context);
    EXPECT_EQ(adapter_.active, nullptr);
    EXPECT_EQ(adapter_.started, count);
    EXPECT_EQ(adapter_.ended, count);
  }

  testing::TestStories stories_;
  FrameAdapter adapter_;
  SessionConfig config_{.adapter = &adapter_};
};

struct ProbeProps {};

template <class Visitor>
void Describe(ProbeProps& /*props*/, Visitor& /*visitor*/) {}

TEST_F(StoryFrameHooks, KeepsTheScopeActiveWhileRendering) {
  bool rendered_in_scope = false;
  Registry registry;
  const ScopedRegistrationTarget target(registry);
  const Component<ProbeProps> probe{
      .title = "Test/Probe", .render = [&](ProbeProps& /*props*/, Ctx& /*ctx*/) {
        rendered_in_scope =
            adapter_.active != nullptr && adapter_.active == ImGui::GetCurrentContext();
      }};
  const auto* story = registry.FindStory("test-probe--default");
  ASSERT_NE(story, nullptr);
  const auto session = StorySession::Create(*story, config_);
  ASSERT_TRUE(session);
  ASSERT_TRUE((*session)->Frame());
  EXPECT_TRUE(rendered_in_scope);
  ExpectReleased(1);
}

TEST_F(StoryFrameHooks, ReleasesBeforeSwitchingSessions) {
  const auto first = stories_.Session("test-label--default", config_);
  const auto second = stories_.Session("test-label--default", config_);
  ASSERT_TRUE(first->Frame());
  ExpectReleased(1);
  ASSERT_TRUE(second->Frame());
  ExpectReleased(2);
  ASSERT_TRUE(first->Frame());
  ExpectReleased(3);
}

TEST_F(StoryFrameHooks, FailedStartHasNoRelease) {
  const auto session = stories_.Session("test-label--default", config_);
  adapter_.fail_start = true;
  const auto failed = session->Frame();
  ASSERT_FALSE(failed);
  EXPECT_EQ(failed.error().message, "The frame failed outside the story: start failed");
  ExpectReleased(0);
  adapter_.fail_start = false;
  EXPECT_TRUE(session->Frame());
  ExpectReleased(1);
}

TEST_F(StoryFrameHooks, ReleasesWhenTheStoryThrows) {
  const auto session = stories_.Session("test-label--throwing", config_);
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"text", "throw"}}));
  EXPECT_FALSE(session->Frame());
  ExpectReleased(1);
}

TEST_F(StoryFrameHooks, ReleasesWhileAnAssertionUnwinds) {
  if (!ImGuiAssertTrap::Available()) {
    GTEST_SKIP() << "this build has no replaceable assertion hook";
  }
  constexpr int kBeyondLineLimit = 10;
  const auto session = stories_.Session("test-label--asserting", config_);
  ASSERT_TRUE(session->ApplyArgsJson(Json{{"lines", kBeyondLineLimit}}));
  EXPECT_FALSE(session->Frame());
  ExpectReleased(1);
}

}  // namespace
}  // namespace dsb::harness
