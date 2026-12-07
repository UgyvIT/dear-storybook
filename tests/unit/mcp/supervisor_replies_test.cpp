// The supervisor's own wording and its reading of a worker's log lines.

#include "supervisor_replies.h"

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "dsb/mcp/supervisor.h"

#include "worker_link.h"

namespace dsb::mcp {
namespace {

TEST(LastLines, KeepsTheEndWithoutAFinalLineBreak) {
  EXPECT_EQ(LastLines("a\nb\nc\n", 2), "b\nc");
  EXPECT_EQ(LastLines("a\nb", 1), "b");
  EXPECT_EQ(LastLines("a\nb", 5), "a\nb");
  EXPECT_EQ(LastLines("", 3), "");
  EXPECT_EQ(LastLines("\n\n", 3), "");
}

TEST(LastLines, CountsALeadingEmptyLine) {
  EXPECT_EQ(LastLines("\nabc", 1), "abc");
  EXPECT_EQ(LastLines("\nabc", 2), "\nabc");
  EXPECT_EQ(LastLines("\n\nabc", 2), "\nabc");
}

TEST(LastLines, KeepsNoLinesForACountOfNone) {
  EXPECT_EQ(LastLines("a\nb", 0), "");
}

TEST(ReplayLine, GivesTheInitializeTheReplayId) {
  const std::optional<std::string> line =
      ReplayLine(R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"x":1}})");
  ASSERT_TRUE(line.has_value());
  const Json replay = Json::parse(line.value_or("{}"));
  EXPECT_EQ(replay.at("id"), kReplayId);
  EXPECT_EQ(replay.at("params"), Json({{"x", 1}}));
  EXPECT_FALSE(ReplayLine("[]"));
}

TEST(DescribeRequest, NamesTheTool) {
  EXPECT_EQ(
      DescribeRequest({.kind = LinePeek::Kind::kRequest, .method = "tools/call", .tool = "render"}),
      "tools/call render");
  EXPECT_EQ(DescribeRequest({.kind = LinePeek::Kind::kRequest, .method = "ping"}), "ping");
}

TEST(OrphanReply, CarriesACrashedWorkersLastWords) {
  const Json crash = Json::parse(OrphanReply(7, "tools/call render",
                                             {.exit_code = -11, .error_tail = "a\nSegfault\n"},
                                             /*asked=*/false));
  EXPECT_EQ(crash.at("id"), 7);
  EXPECT_EQ(crash.at("error").at("code"), kWorkerUnavailable);
  EXPECT_EQ(crash.at("error").at("data"), Json({{"exitCode", -11}, {"stderr", "a\nSegfault"}}));
  const Json stopped =
      Json::parse(OrphanReply("x", "ping", {.exit_code = std::nullopt}, /*asked=*/true));
  EXPECT_EQ(stopped.at("error").at("message"), "The worker was stopped before it answered ping");
  EXPECT_EQ(stopped.at("error").at("data"), Json({{"exitCode", nullptr}}));
}

TEST(ParseWorkerLogLine, KeepsTheLevelAndCategoryOfALogLine) {
  using Line = RelayedLogLine;
  EXPECT_EQ(ParseWorkerLogLine("[warn] fake: about to crash"),
            (Line{.level = LogLevel::kWarn, .category = "fake", .message = "about to crash"}));
  EXPECT_EQ(ParseWorkerLogLine("[debug] mcp: Request 1: 'ping'"),
            (Line{.level = LogLevel::kDebug, .category = "mcp", .message = "Request 1: 'ping'"}));
  EXPECT_EQ(ParseWorkerLogLine("[error] no category here"),
            (Line{.level = LogLevel::kError, .category = "", .message = "no category here"}));
  EXPECT_EQ(ParseWorkerLogLine("[info] two words: then text"),
            (Line{.level = LogLevel::kInfo, .category = "", .message = "two words: then text"}));
}

TEST(ParseWorkerLogLine, RelaysAnyOtherLineAsAWarning) {
  for (const char* line : {"free(): invalid pointer", "[loud] x", "[warn]x", "["}) {
    EXPECT_EQ(ParseWorkerLogLine(line),
              (RelayedLogLine{.level = LogLevel::kWarn, .category = "worker", .message = line}));
  }
}

}  // namespace
}  // namespace dsb::mcp
