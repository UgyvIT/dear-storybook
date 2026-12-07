// Host adapters that keep state for the current context in a global, as applications often
// keep their theme (with font pointers into the context's atlas): a session must never draw a
// frame on another session's leftovers.

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/host_adapter.h"
#include "dsb/harness/story_session.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

// Remembers the context ApplyMode styled, as a global theme would, and counts the frames that
// began in another one. Failing, it throws once it has styled, as a theme whose last step fails.
class GlobalThemeAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {
    styled_ = ImGui::GetCurrentContext();
    ++applied_;
    if (failing_) {
      throw std::runtime_error("the theme failed halfway");
    }
  }
  void LoadFonts(float /*scale*/) override {}
  void BeginFrame(float /*dt*/) override {
    if (styled_ != ImGui::GetCurrentContext()) {
      ++mismatches_;
    }
  }

  [[nodiscard]] int Applied() const noexcept { return applied_; }
  [[nodiscard]] int Mismatches() const noexcept { return mismatches_; }
  void SetFailing(bool failing) noexcept { failing_ = failing; }

 private:
  bool failing_ = false;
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

// The global then holds the failed session's context, which is gone: the other session styles
// its own again.
TEST_F(StorySessionAdapterTest, ReappliesTheModeAfterAnotherSessionFailedToApplyIt) {
  const std::unique_ptr<StorySession> canvas = Session();
  ASSERT_TRUE(canvas->Frame());
  adapter_.SetFailing(true);
  EXPECT_FALSE(Session()->Frame());
  adapter_.SetFailing(false);
  ASSERT_TRUE(canvas->Frame());
  EXPECT_EQ(adapter_.Mismatches(), 0);
}

// Fails to load its fonts, as a host whose font file is missing.
class MissingFontAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override { throw std::runtime_error("no Inter.ttf"); }
};

// The host's code runs around the story, which has its own catch: what it throws fails the
// frame, as a failed assertion does, instead of ending the program.
TEST(StorySessionAdapter, ReportsAnExceptionFromTheHost) {
  const testing::TestStories stories;
  MissingFontAdapter adapter;
  SessionConfig config;
  config.adapter = &adapter;
  const std::unique_ptr<StorySession> session = stories.Session("test-label--default", config);
  const Expected<FrameMetrics> frame = session->Frame();
  ASSERT_FALSE(frame);
  EXPECT_EQ(frame.error().message, "The frame failed outside the story: no Inter.ttf");
  ASSERT_FALSE(session->Logs().Entries().empty());
  EXPECT_EQ(session->Logs().Entries().back().source, LogSource::kHarness);
}

// Throws what is not a std::exception, as code built on another error type may.
class ForeignExceptionAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  void BeginFrame(float /*dt*/) override {
    throw 42;  // NOLINT(bugprone-std-exception-baseclass)
  }
};

TEST(StorySessionAdapter, ReportsAnExceptionOfAnyTypeFromTheHost) {
  const testing::TestStories stories;
  ForeignExceptionAdapter adapter;
  SessionConfig config;
  config.adapter = &adapter;
  const std::unique_ptr<StorySession> session = stories.Session("test-label--default", config);
  const Expected<FrameMetrics> frame = session->Frame();
  ASSERT_FALSE(frame);
  EXPECT_EQ(frame.error().message,
            "The frame failed outside the story: an exception not derived from std::exception");
}

// Once told to forget them, knows none of the background zones, as a host that throws for a
// name it does not expect.
class ForgetfulZoneAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] std::optional<std::uint32_t> BackgroundColor(std::string_view zone) const override {
    if (forgot_) {
      throw std::out_of_range("no zone " + std::string(zone));
    }
    return std::nullopt;
  }
  void Forget() { forgot_ = true; }

 private:
  bool forgot_ = false;
};

// The background is the host's too: asked for while the frame was captured, outside the trap,
// what it threw left Capture() and could end the program.
TEST(StorySessionAdapter, ReportsAnExceptionFromTheBackgroundColour) {
  const testing::TestStories stories;
  ForgetfulZoneAdapter adapter;
  SessionConfig config;
  config.adapter = &adapter;
  const std::unique_ptr<StorySession> session = stories.Session("test-label--default", config);
  ASSERT_TRUE(session->Settle());
  ASSERT_FALSE(session->ContentRect().Empty());
  adapter.Forget();
  const Expected<FrameMetrics> frame = session->Frame();
  ASSERT_FALSE(frame);
  EXPECT_EQ(frame.error().message, "The frame failed outside the story: no zone surface");
  EXPECT_TRUE(session->Capture().Empty());
  EXPECT_TRUE(session->ContentRect().Empty()) << "no picture, so no part of the canvas shows one";
}

}  // namespace
}  // namespace dsb::harness
