// Host adapters that keep state for the current context in a global, as applications often
// keep their theme (with font pointers into the context's atlas): a session must never draw a
// frame on another session's leftovers.

#include <memory>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/host_adapter.h"
#include "dsb/harness/story_session.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

// Remembers the context ApplyMode styled, as a global theme would, and counts the frames that
// began in another one.
class GlobalThemeAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {
    styled_ = ImGui::GetCurrentContext();
    ++applied_;
  }
  void LoadFonts(float /*scale*/) override {}
  void BeginFrame(float /*dt*/) override {
    if (styled_ != ImGui::GetCurrentContext()) {
      ++mismatches_;
    }
  }

  [[nodiscard]] int Applied() const noexcept { return applied_; }
  [[nodiscard]] int Mismatches() const noexcept { return mismatches_; }

 private:
  ImGuiContext* styled_ = nullptr;
  int applied_ = 0;
  int mismatches_ = 0;
};

class StorySessionAdapterTest : public ::testing::Test {
 protected:
  [[nodiscard]] std::unique_ptr<StorySession> Session() const {
    SessionConfig config;
    config.adapter = &adapter_;
    return stories_.Session("test-label--default", config);
  }

  testing::TestStories stories_;
  mutable GlobalThemeAdapter adapter_;
};

TEST_F(StorySessionAdapterTest, ReappliesTheModeAfterAnotherSessionRan) {
  const std::unique_ptr<StorySession> canvas = Session();
  ASSERT_TRUE(canvas->Frame());
  {
    // A thumbnail rendered in between, in a context of its own that is gone afterwards.
    const std::unique_ptr<StorySession> thumbnail = Session();
    ASSERT_TRUE(thumbnail->Frame());
  }
  ASSERT_TRUE(canvas->Frame());
  EXPECT_EQ(adapter_.Mismatches(), 0);
}

TEST_F(StorySessionAdapterTest, AppliesTheModeOnceWhileOneSessionRunsAlone) {
  const std::unique_ptr<StorySession> session = Session();
  for (int frame = 0; frame < 3; ++frame) {
    ASSERT_TRUE(session->Frame());
  }
  EXPECT_EQ(adapter_.Applied(), 1);
}

TEST_F(StorySessionAdapterTest, TwoSessionsTakingTurnsEachDrawInTheirOwnContext) {
  const std::unique_ptr<StorySession> first = Session();
  const std::unique_ptr<StorySession> second = Session();
  for (int frame = 0; frame < 3; ++frame) {
    ASSERT_TRUE(first->Frame());
    ASSERT_TRUE(second->Frame());
  }
  EXPECT_EQ(adapter_.Mismatches(), 0);
}

}  // namespace
}  // namespace dsb::harness
