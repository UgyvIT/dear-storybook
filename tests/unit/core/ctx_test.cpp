#include "dsb/core/ctx.h"

#include <string_view>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "support/expected_access.h"

namespace dsb {
namespace {

using dsb::testing::ValueOf;

class MockSink : public CtxSink {
 public:
  MOCK_METHOD(void, OnAction, (std::string_view name, std::string_view payload), (override));
  MOCK_METHOD(void, OnLog, (LogLevel level, std::string_view text), (override));
  MOCK_METHOD(void, OnMarkTarget, (), (override));
};

TEST(Ctx, ForwardsActionsLogsAndTargetsToTheSink) {
  ::testing::StrictMock<MockSink> sink;
  const CtxState state;
  Random rng;
  Ctx ctx(sink, state, rng);

  EXPECT_CALL(sink, OnAction(std::string_view("clicked"), std::string_view("primary")));
  EXPECT_CALL(sink, OnAction(std::string_view("closed"), std::string_view("")));
  EXPECT_CALL(sink, OnLog(LogLevel::kWarn, std::string_view("slow")));
  EXPECT_CALL(sink, OnMarkTarget());
  ctx.Action("clicked", "primary");
  ctx.Action("closed");
  ctx.Log(LogLevel::kWarn, "slow");
  ctx.MarkTarget();
}

TEST(Ctx, ReadsTheLiveStateOfTheHarness) {
  NullCtxSink sink;
  CtxState state;
  Random rng;
  const Ctx ctx(sink, state, rng);
  EXPECT_EQ(ctx.Frame(), 0);

  state.frame = 3;
  state.time = 0.05;
  state.mode.theme = "light";
  state.mode.reduced_motion = true;
  state.forced.hover = true;
  EXPECT_EQ(ctx.Frame(), 3);
  EXPECT_DOUBLE_EQ(ctx.Time(), 0.05);
  EXPECT_EQ(ctx.CurrentMode().theme, "light");
  EXPECT_TRUE(ctx.ReducedMotion());
  EXPECT_TRUE(ctx.Forced().hover);
}

TEST(Ctx, HandsOutTheSessionsRandomGenerator) {
  NullCtxSink sink;
  const CtxState state;
  Random rng(42);
  Ctx ctx(sink, state, rng);
  Random same(42);
  EXPECT_EQ(ctx.Rng().NextU64(), same.NextU64());
  EXPECT_EQ(&ctx.Rng(), &rng);
}

TEST(ForcedState, ReportsWhetherAnyStateIsForced) {
  EXPECT_FALSE(ForcedState{}.Any());
  EXPECT_TRUE((ForcedState{.error = true}).Any());
}

TEST(ParseForcedState, ReadsNamesInAnyOrderAndCase) {
  const Expected<ForcedState> state = ParseForcedState(" Disabled ,hover");
  ASSERT_TRUE(state);
  EXPECT_EQ(*state, (ForcedState{.hover = true, .disabled = true}));
}

TEST(ParseForcedState, TreatsEmptyAndNoneAsNothingForced) {
  EXPECT_EQ(ValueOf(ParseForcedState("")), ForcedState{});
  EXPECT_EQ(ValueOf(ParseForcedState("none")), ForcedState{});
}

TEST(ParseForcedState, SuggestsTheClosestName) {
  const Expected<ForcedState> state = ParseForcedState("hover,focsu");
  ASSERT_FALSE(state);
  EXPECT_EQ(state.error().message,
            "Unknown state 'focsu'; did you mean 'focus'? "
            "(valid: hover, pressed, focus, disabled, loading, error, none)");
}

TEST(FormatForcedState, WritesTheCanonicalOrder) {
  EXPECT_EQ(FormatForcedState({}), "none");
  EXPECT_EQ(FormatForcedState({.focus = true, .loading = true}), "focus,loading");
  // A new state fails this until `all` names it too.
  static_assert(sizeof(ForcedState) == 6 * sizeof(bool), "set every state of ForcedState below");
  const ForcedState all{.hover = true,
                        .pressed = true,
                        .focus = true,
                        .disabled = true,
                        .loading = true,
                        .error = true};
  EXPECT_EQ(ParseForcedState(FormatForcedState(all)).value_or(ForcedState{}), all);
}

}  // namespace
}  // namespace dsb
