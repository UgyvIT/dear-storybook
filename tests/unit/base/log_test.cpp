#include "dsb/base/log.h"

#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace dsb {
namespace {

struct CapturedRecord {
  LogLevel level;
  std::string category;
  std::string message;
};

class RecordingSink final : public LogSink {
 public:
  void Write(const LogRecord& record) override {
    records.push_back({record.level, std::string(record.category), std::string(record.message)});
  }
  std::vector<CapturedRecord> records;
};

class LoggerTest : public ::testing::Test {
 protected:
  void SetUp() override { previous_level_ = Logger::Global().Level(); }
  void TearDown() override { Logger::Global().SetLevel(previous_level_); }

  std::shared_ptr<RecordingSink> sink_ = std::make_shared<RecordingSink>();

 private:
  LogLevel previous_level_ = LogLevel::kInfo;
};

TEST_F(LoggerTest, FormatsArgumentsIntoTheMessage) {
  const ScopedLogSink scope(sink_);
  LogInfo("cli", "rendered {} stories in {} ms", 3, 12);
  ASSERT_EQ(sink_->records.size(), 1U);
  EXPECT_EQ(sink_->records[0].level, LogLevel::kInfo);
  EXPECT_EQ(sink_->records[0].category, "cli");
  EXPECT_EQ(sink_->records[0].message, "rendered 3 stories in 12 ms");
}

TEST_F(LoggerTest, DropsRecordsBelowTheThreshold) {
  const ScopedLogSink scope(sink_);
  Logger::Global().SetLevel(LogLevel::kWarn);
  LogDebug("x", "hidden");
  LogInfo("x", "hidden");
  LogWarn("x", "shown");
  LogError("x", "shown too");
  ASSERT_EQ(sink_->records.size(), 2U);
  EXPECT_EQ(sink_->records[0].level, LogLevel::kWarn);
  EXPECT_EQ(sink_->records[1].level, LogLevel::kError);
}

TEST_F(LoggerTest, ScopedSinkRestoresThePreviousSink) {
  auto outer = std::make_shared<RecordingSink>();
  const ScopedLogSink outer_scope(outer);
  {
    const ScopedLogSink inner_scope(sink_);
    LogWarn("x", "inner");
  }
  LogWarn("x", "outer");
  ASSERT_EQ(sink_->records.size(), 1U);
  ASSERT_EQ(outer->records.size(), 1U);
  EXPECT_EQ(outer->records[0].message, "outer");
}

TEST_F(LoggerTest, StderrSinkWritesLevelCategoryAndMessage) {
  StderrLogSink sink;
  ::testing::internal::CaptureStderr();
  sink.Write(LogRecord{LogLevel::kWarn, "mcp", "worker restarted"});
  sink.Write(LogRecord{LogLevel::kError, "", "no category"});
  EXPECT_EQ(::testing::internal::GetCapturedStderr(),
            "[warn] mcp: worker restarted\n[error] no category\n");
}

TEST(LogLevel, NamesRoundTripThroughParse) {
  for (const LogLevel level :
       {LogLevel::kTrace, LogLevel::kDebug, LogLevel::kInfo, LogLevel::kWarn, LogLevel::kError}) {
    EXPECT_EQ(ParseLogLevel(LogLevelName(level)), level);
  }
}

TEST(LogLevel, ParseAcceptsAliasesAndRejectsUnknownNames) {
  EXPECT_EQ(ParseLogLevel("WARNING"), LogLevel::kWarn);
  EXPECT_EQ(ParseLogLevel("Error"), LogLevel::kError);
  EXPECT_FALSE(ParseLogLevel("verbose").has_value());
}

TEST(LogLine, NamesTheLevelAndTheCategory) {
  EXPECT_EQ(FormatLogLine({.level = LogLevel::kWarn, .category = "mcp", .message = "slow"}),
            "[warn] mcp: slow\n");
  EXPECT_EQ(FormatLogLine({.level = LogLevel::kError, .message = "broken"}), "[error] broken\n");
}

TEST_F(LoggerTest, WritesLinesToTheStreamOfAStreamSink) {
  std::ostringstream out;
  {
    const ScopedLogSink scope(std::make_shared<StreamLogSink>(out));
    LogInfo("cli", "first");
    LogError("cli", "second {}", 2);
  }
  EXPECT_EQ(out.str(), "[info] cli: first\n[error] cli: second 2\n");
}

}  // namespace
}  // namespace dsb
