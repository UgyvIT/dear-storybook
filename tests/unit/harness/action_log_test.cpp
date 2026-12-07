#include "dsb/harness/action_log.h"

#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

namespace dsb::harness {
namespace {

TEST(ActionLog, KeepsRecordsInOrder) {
  ActionLog actions;
  actions.Add({.name = "clicked", .payload = "", .frame = 2, .time = 0.5});
  actions.Add({.name = "toggled", .payload = "true", .frame = 3, .time = 0.75});
  ASSERT_EQ(actions.Entries().size(), 2U);
  EXPECT_EQ(actions.Entries()[0],
            (ActionRecord{.name = "clicked", .payload = "", .frame = 2, .time = 0.5}));
  EXPECT_EQ(actions.Entries()[1].payload, "true");
  EXPECT_EQ(actions.Total(), 2U);
}

TEST(ActionLog, DropsTheOldestRecordsBeyondItsLimit) {
  ActionLog actions;
  const std::size_t total = ActionLog::kMaxEntries + 7;
  for (std::size_t i = 0; i < total; ++i) {
    actions.Add(
        {.name = "tick", .payload = std::to_string(i), .frame = static_cast<int>(i), .time = 0.0});
  }
  EXPECT_LE(actions.Entries().size(), ActionLog::kMaxEntries);
  EXPECT_EQ(actions.Total(), total);
  ASSERT_FALSE(actions.Entries().empty());
  EXPECT_EQ(actions.Entries().front().payload, std::to_string(actions.Dropped()));
  EXPECT_EQ(actions.Entries().back().payload, std::to_string(total - 1));
}

TEST(ActionLog, ClearsEverything) {
  ActionLog actions;
  actions.Add({.name = "clicked", .payload = "", .frame = 0, .time = 0.0});
  actions.Clear();
  EXPECT_TRUE(actions.Entries().empty());
  EXPECT_EQ(actions.Total(), 0U);
}

TEST(ActionLog, StartsARunOfItsOwnAtEachClear) {
  ActionLog first;
  const ActionLog second;
  EXPECT_NE(first.Run(), second.Run());
  const std::uint64_t before = first.Run();
  first.Clear();
  EXPECT_NE(first.Run(), before);
  EXPECT_NE(first.Run(), second.Run());
}

}  // namespace
}  // namespace dsb::harness
