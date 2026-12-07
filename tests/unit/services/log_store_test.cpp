#include "dsb/services/log_store.h"

#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::services {
namespace {

// Remembers what reached it.
class RecordingSink final : public LogSink {
 public:
  void Write(const LogRecord& record) override { messages.emplace_back(record.message); }
  std::vector<std::string> messages;
};

std::vector<std::string> Messages(const LogsResult& result) {
  std::vector<std::string> messages;
  messages.reserve(result.entries.size());
  for (const LogItem& item : result.entries) {
    messages.push_back(item.message);
  }
  return messages;
}

void Write(LogStore& store, LogLevel level, std::string_view message) {
  store.Write({.level = level, .category = "test", .message = message});
}

TEST(LogStore, ReturnsTheMessagesOldestFirstWithSequenceNumbers) {
  LogStore store;
  Write(store, LogLevel::kInfo, "first");
  Write(store, LogLevel::kWarn, "second");
  const LogsResult result = store.Recent({});
  ASSERT_EQ(result.entries.size(), 2U);
  EXPECT_EQ(
      result.entries[0],
      (LogItem{.sequence = 1, .level = LogLevel::kInfo, .category = "test", .message = "first"}));
  EXPECT_EQ(result.entries[1].sequence, 2U);
  EXPECT_EQ(result.dropped, 0U);
}

TEST(LogStore, ReturnsTheMostRecentUpToTheLimit) {
  LogStore store;
  for (const char* message : {"a", "b", "c", "d"}) {
    Write(store, LogLevel::kInfo, message);
  }
  EXPECT_EQ(Messages(store.Recent({.limit = 2})), (std::vector<std::string>{"c", "d"}));
  EXPECT_EQ(store.Recent({.limit = 2}).dropped, 0U);  // left out by the limit, not dropped
}

TEST(LogStore, FiltersByLevel) {
  LogStore store;
  Write(store, LogLevel::kDebug, "noise");
  Write(store, LogLevel::kError, "broken");
  Write(store, LogLevel::kWarn, "odd");
  EXPECT_EQ(Messages(store.Recent({.min_level = LogLevel::kWarn})),
            (std::vector<std::string>{"broken", "odd"}));
}

TEST(LogStore, ForgetsTheOldestAndCountsWhatItForgot) {
  LogStore store(2);
  Write(store, LogLevel::kDebug, "a");
  Write(store, LogLevel::kWarn, "b");
  Write(store, LogLevel::kInfo, "c");
  Write(store, LogLevel::kInfo, "d");
  EXPECT_EQ(Messages(store.Recent({})), (std::vector<std::string>{"c", "d"}));
  EXPECT_EQ(store.Recent({}).dropped, 2U);
  EXPECT_EQ(store.Recent({.min_level = LogLevel::kWarn}).dropped, 1U);
  EXPECT_EQ(store.Recent({.min_level = LogLevel::kError}).dropped, 0U);
  EXPECT_EQ(store.Recent({}).entries.back().sequence, 4U);
}

TEST(LogStore, PassesEveryMessageOn) {
  auto next = std::make_shared<RecordingSink>();
  LogStore store(1, next);
  Write(store, LogLevel::kInfo, "a");
  Write(store, LogLevel::kInfo, "b");
  EXPECT_EQ(next->messages, (std::vector<std::string>{"a", "b"}));
}

TEST(LogStore, ReceivesTheGlobalLoggersMessagesWhenInstalled) {
  auto store = std::make_shared<LogStore>();
  {
    const ScopedLogSink installed(store);
    LogWarn("test", "disk {} is full", 2);
  }
  EXPECT_EQ(Messages(store->Recent({})), (std::vector<std::string>{"disk 2 is full"}));
}

TEST(LogStore, AcceptsMessagesFromSeveralThreads) {
  LogStore store(10000);
  std::vector<std::thread> threads;
  threads.reserve(4);
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&store] {
      for (int i = 0; i < 250; ++i) {
        Write(store, LogLevel::kInfo, "x");
      }
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  const LogsResult result = store.Recent({.limit = 2000});
  EXPECT_EQ(result.entries.size(), 1000U);
  EXPECT_EQ(result.entries.back().sequence, 1000U);
}

TEST(WorkbenchLogs, ReadsTheStoreInUse) {
  const dsb::testing::FixtureStorybook stories;
  WorkbenchService service(stories.Get(), nullptr, {});
  EXPECT_TRUE(service.GetLogs({}).entries.empty());
  auto store = std::make_shared<LogStore>();
  Write(*store, LogLevel::kError, "boom");
  service.UseLogStore(store);
  EXPECT_EQ(Messages(service.GetLogs({})), (std::vector<std::string>{"boom"}));
}

}  // namespace
}  // namespace dsb::services
