#include "dsb/harness/log_capture.h"

#include <cstddef>
#include <string>

#include <gtest/gtest.h>

namespace dsb::harness {
namespace {

TEST(LogCapture, KeepsEntriesInOrderWithTheirFrame) {
  LogCapture logs;
  logs.Add(LogLevel::kInfo, LogSource::kStory, "first");
  logs.SetFrame(3);
  logs.Add(LogLevel::kWarn, LogSource::kImGuiError, "second");
  ASSERT_EQ(logs.Entries().size(), 2U);
  EXPECT_EQ(
      logs.Entries()[0],
      (LogEntry{
          .level = LogLevel::kInfo, .source = LogSource::kStory, .message = "first", .frame = 0}));
  EXPECT_EQ(logs.Entries()[1].frame, 3);
  EXPECT_EQ(logs.Entries()[1].source, LogSource::kImGuiError);
}

TEST(LogCapture, CountsByMinimumLevel) {
  LogCapture logs;
  logs.Add(LogLevel::kDebug, LogSource::kStory, "a");
  logs.Add(LogLevel::kWarn, LogSource::kStory, "b");
  logs.Add(LogLevel::kWarn, LogSource::kImGuiError, "c");
  logs.Add(LogLevel::kError, LogSource::kImGuiAssert, "d");
  EXPECT_EQ(logs.CountAtLeast(LogLevel::kTrace), 4U);
  EXPECT_EQ(logs.CountAtLeast(LogLevel::kWarn), 3U);
  EXPECT_EQ(logs.CountAtLeast(LogLevel::kError), 1U);
}

TEST(LogCapture, DropsTheOldestEntriesBeyondItsLimit) {
  LogCapture logs;
  const std::size_t total = LogCapture::kMaxEntries + 10;
  for (std::size_t i = 0; i < total; ++i) {
    logs.Add(LogLevel::kInfo, LogSource::kStory, std::to_string(i));
  }
  EXPECT_LE(logs.Entries().size(), LogCapture::kMaxEntries);
  EXPECT_EQ(logs.Entries().size() + logs.Dropped(), total);
  ASSERT_FALSE(logs.Entries().empty());
  EXPECT_EQ(logs.Entries().back().message, std::to_string(total - 1));
  EXPECT_EQ(logs.Entries().front().message, std::to_string(logs.Dropped()));
  EXPECT_EQ(logs.CountAtLeast(LogLevel::kInfo), total);  // counts include dropped entries
}

TEST(LogCapture, ClearsEverything) {
  LogCapture logs;
  logs.Add(LogLevel::kError, LogSource::kHarness, "x");
  logs.Clear();
  EXPECT_TRUE(logs.Entries().empty());
  EXPECT_EQ(logs.CountAtLeast(LogLevel::kTrace), 0U);
  EXPECT_EQ(logs.Dropped(), 0U);
}

TEST(LogSourceName, NamesEverySource) {
  EXPECT_EQ(LogSourceName(LogSource::kImGuiError), "imgui-error");
  EXPECT_EQ(LogSourceName(LogSource::kImGuiAssert), "imgui-assert");
  EXPECT_EQ(LogSourceName(LogSource::kStory), "story");
  EXPECT_EQ(LogSourceName(LogSource::kHarness), "harness");
}

}  // namespace
}  // namespace dsb::harness
