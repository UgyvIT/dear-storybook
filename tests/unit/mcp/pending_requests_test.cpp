// The supervisor's record of the requests a worker has not answered.

#include "pending_requests.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb::mcp {
namespace {

TEST(PendingRequests, FindsARequestByItsId) {
  PendingRequests pending;
  pending.Add({.id = 7, .what = "tools/call render", .generation = 1});
  pending.Add({.id = "7", .what = "ping", .generation = 1});
  const PendingRequests::Request* number = pending.Find(7);
  ASSERT_NE(number, nullptr);
  EXPECT_EQ(number->what, "tools/call render");
  const PendingRequests::Request* text = pending.Find("7");  // another id: JSON tells them apart
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->what, "ping");
  EXPECT_EQ(pending.Find(8), nullptr);
}

// A worker answers only what was sent to it: a reply of one stopped since answers nothing.
TEST(PendingRequests, TakesOnlyAReplyFromTheWorkerItWentTo) {
  PendingRequests pending;
  pending.Add({.id = 1, .what = "ping", .generation = 2});
  EXPECT_FALSE(pending.Answer(1, 1));
  EXPECT_NE(pending.Find(1), nullptr);
  EXPECT_TRUE(pending.Answer(1, 2));
  EXPECT_EQ(pending.Find(1), nullptr);
  EXPECT_FALSE(pending.Answer(1, 2));
}

TEST(PendingRequests, TakesWhatAnExitedWorkerLeftBehind) {
  PendingRequests pending;
  pending.Add({.id = 2, .what = "b", .generation = 1});
  pending.Add({.id = 1, .what = "a", .generation = 1});
  pending.Add({.id = 3, .what = "c", .generation = 2});
  const std::vector<PendingRequests::Request> orphans = pending.TakeAll(1);
  ASSERT_EQ(orphans.size(), 2U);
  EXPECT_EQ(orphans[0].what, "a");
  EXPECT_EQ(orphans[1].what, "b");
  EXPECT_EQ(pending.Find(1), nullptr);
  EXPECT_NE(pending.Find(3), nullptr);
  EXPECT_TRUE(pending.TakeAll(1).empty());
}

}  // namespace
}  // namespace dsb::mcp
