#include <memory>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/core/forced_state.h"
#include "dsb/harness/story_session.h"

#include "support/expected_access.h"
#include "support/golden_image.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

using dsb::testing::ValueOf;

class ForcedStateGolden : public ::testing::TestWithParam<std::string_view> {
 protected:
  testing::TestStories stories_;
};

// The button story in each forced state, as reviewers see it in the GUI and in snapshots.
TEST_P(ForcedStateGolden, MatchesTheBaseline) {
  SessionConfig config;
  config.forced = ValueOf(ParseForcedState(GetParam()));
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--hint", config);
  ASSERT_TRUE(session->Settle());
  EXPECT_TRUE(testing::MatchesGoldenImage("harness/forced_" + std::string(GetParam()) + ".png",
                                          session->Capture()));
}

INSTANTIATE_TEST_SUITE_P(States, ForcedStateGolden,
                         ::testing::Values("none", "hover", "pressed", "focus", "disabled"));

}  // namespace
}  // namespace dsb::harness
