// ADR 0005: a capture redrawn only where it changed is the capture a whole rasterization gives,
// byte for byte. Demo stories with hover states, an animation, a table and text are stepped with
// the mouse sweeping their canvas, at pixel density 1, 1.5 and 2, in two sessions fed the same
// input: one incremental, one rasterizing every changed frame whole.

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/harness/story_session.h"
#include "dsb/image/ops.h"

namespace {

using dsb::harness::CaptureChange;
using dsb::harness::FrameInput;
using dsb::harness::SessionConfig;
using dsb::harness::StorySession;

constexpr int kFrames = 72;

std::unique_ptr<StorySession> Open(const std::string& id, dsb::HostAdapter& adapter,
                                   bool incremental) {
  const dsb::StoryEntry* story = dsb::Registry::Global().FindStory(id);
  if (story == nullptr) {
    return nullptr;
  }
  SessionConfig config{.adapter = &adapter, .incremental_capture = incremental};
  config.mode.viewport = {.width = 1366, .height = 768, .preset = "laptop"};
  auto session = StorySession::Create(*story, config);
  return session ? std::move(*session) : nullptr;
}

// Across the canvas once, and down and up twelve times on the way: over every control and off.
FrameInput Sweep(const dsb::Rect& canvas, int frame, float density) {
  const float along = static_cast<float>(frame) / static_cast<float>(kFrames);
  const float across = static_cast<float>(frame % 12) / 12.0F;
  return {.mouse_inside = true,
          .mouse_x = static_cast<float>(canvas.width) * along,
          .mouse_y = static_cast<float>(canvas.height) * across,
          .pixel_density = density};
}

struct Count {
  int partial = 0;
  int whole = 0;
};

// Outside its damage a partly redrawn picture is the one before.
void ExpectUnchangedOutside(const dsb::Image& before, const dsb::Image& picture,
                            const CaptureChange& change, int frame) {
  dsb::Image outside = picture;
  dsb::Fill(outside, change.rect, {});
  dsb::Image expected = before;
  dsb::Fill(expected, change.rect, {});
  EXPECT_EQ(outside, expected) << "frame " << frame;
}

// A redrawn picture: partly, against the one before, or whole.
void CheckRedraw(const dsb::Image& before, std::uint64_t before_version, StorySession& session,
                 int frame, Count& count) {
  const CaptureChange change = session.CaptureDamage();
  const dsb::Image& picture = session.Capture();
  if (change.since == 0) {
    ++count.whole;
    EXPECT_EQ(change.rect, picture.Bounds());
    return;
  }
  ++count.partial;
  EXPECT_EQ(change.since, before_version);
  ExpectUnchangedOutside(before, picture, change, frame);
}

// Steps both sessions and checks every capture; counts how the incremental one got there.
Count Compare(StorySession& incremental, StorySession& whole, float density) {
  Count count;
  dsb::Image before;
  std::uint64_t before_version = 0;
  for (int frame = 0; frame < kFrames; ++frame) {
    const FrameInput input = Sweep(incremental.Canvas(), frame, density);
    EXPECT_TRUE(incremental.Frame(input));
    EXPECT_TRUE(whole.Frame(input));
    const dsb::Image& picture = incremental.Capture();
    if (picture != whole.Capture()) {
      ADD_FAILURE() << "frame " << frame << ": the incremental capture differs from a whole one";
      return count;
    }
    if (incremental.CaptureVersion() != before_version) {
      CheckRedraw(before, before_version, incremental, frame, count);
    }
    before = picture;
    before_version = incremental.CaptureVersion();
  }
  return count;
}

class DemoCaptureDamage : public ::testing::TestWithParam<std::string> {};

TEST_P(DemoCaptureDamage, EqualsAWholeRasterizationAtEveryDensity) {
  const std::unique_ptr<dsb::HostAdapter> adapter = dsb::CreateHostAdapter();
  for (const float density : {1.0F, 1.5F, 2.0F}) {
    const auto incremental = Open(GetParam(), *adapter, true);
    const auto whole = Open(GetParam(), *adapter, false);
    ASSERT_TRUE(incremental && whole) << GetParam();
    const Count count = Compare(*incremental, *whole, density);
    EXPECT_GE(count.partial, 1) << GetParam() << " never took the partial path";
  }
}

INSTANTIATE_TEST_SUITE_P(Stories, DemoCaptureDamage,
                         ::testing::Values("actions-button--all-variants",
                                           "actions-button--loading", "data-data-table--selectable",
                                           "inputs-calendar--all-sizes",
                                           "feedback-progress-bar--indeterminate"),
                         [](const auto& info) {
                           std::string name = info.param;
                           std::erase(name, '-');
                           return name;
                         });

}  // namespace
