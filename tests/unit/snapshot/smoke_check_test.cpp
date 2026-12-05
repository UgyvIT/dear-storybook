#include "smoke_check.h"

#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/error.h"
#include "dsb/harness/log_capture.h"

namespace dsb::snapshot {
namespace {

using harness::LogEntry;
using harness::LogSource;
using harness::RenderOutput;

// A render that drew one quad into a 4x4 image and logged `logs`.
RenderOutput Drawn(std::vector<LogEntry> logs = {}) {
  RenderOutput output;
  output.image = Image(4, 4, {.r = 9, .g = 9, .b = 9, .a = 255});
  output.metrics.vertices = 4;
  output.metrics.image_width = 4;
  output.metrics.image_height = 4;
  for (const LogEntry& entry : logs) {
    output.metrics.warning_count += entry.level >= LogLevel::kWarn ? 1 : 0;
  }
  output.logs = std::move(logs);
  return output;
}

TestCaseResult Smoke(const Expected<RenderOutput>& render) {
  TestCaseResult result;
  result.status = TestStatus::kError;  // CheckSmoke must overwrite it
  CheckSmoke(render, result);
  return result;
}

TEST(SmokeCheckTest, PassesARenderThatDrewWithoutWarnings) {
  const TestCaseResult result =
      Smoke(Drawn({{.level = LogLevel::kInfo, .source = LogSource::kStory, .message = "hi"}}));
  EXPECT_EQ(result.status, TestStatus::kPassed);
  EXPECT_EQ(result.message, "");
  EXPECT_EQ(result.metrics.vertices, 4);
  ASSERT_EQ(result.logs.size(), 1U);
  EXPECT_EQ(result.logs.front().message, "hi");
}

TEST(SmokeCheckTest, FailsARenderThatFailed) {
  const TestCaseResult result =
      Smoke(MakeError(ErrorCode::kInternal, "IM_ASSERT(x) failed at a.cpp:3"));
  EXPECT_EQ(result.status, TestStatus::kFailed);
  EXPECT_EQ(result.message, "The story failed to render: IM_ASSERT(x) failed at a.cpp:3");
  EXPECT_EQ(result.metrics.vertices, 0);
}

TEST(SmokeCheckTest, QuotesTheFirstWarning) {
  const TestCaseResult result = Smoke(Drawn({
      {.level = LogLevel::kInfo, .source = LogSource::kStory, .message = "fine"},
      {.level = LogLevel::kWarn, .source = LogSource::kImGuiError, .message = "Missing PopID()"},
      {.level = LogLevel::kError, .source = LogSource::kStory, .message = "worse"},
  }));
  EXPECT_EQ(result.status, TestStatus::kFailed);
  EXPECT_EQ(result.message, "Logged 2 warnings; the first: imgui-error: Missing PopID()");
}

TEST(SmokeCheckTest, CountsAnErrorAsAWarning) {
  const TestCaseResult result =
      Smoke(Drawn({{.level = LogLevel::kError, .source = LogSource::kStory, .message = "bad"}}));
  EXPECT_EQ(result.status, TestStatus::kFailed);
  EXPECT_EQ(result.message, "Logged 1 warning; the first: story: bad");
}

TEST(SmokeCheckTest, CountsWarningsTheBoundedLogDropped) {
  RenderOutput output = Drawn();
  output.metrics.warning_count = 1200;
  const TestCaseResult result = Smoke(output);
  EXPECT_EQ(result.status, TestStatus::kFailed);
  EXPECT_EQ(result.message, "Logged 1200 warnings");
}

TEST(SmokeCheckTest, FailsARenderThatDrewNothing) {
  RenderOutput no_vertices = Drawn();
  no_vertices.metrics.vertices = 0;
  EXPECT_EQ(Smoke(no_vertices).message, "The story drew nothing");
  RenderOutput no_image = Drawn();
  no_image.image = Image{};
  EXPECT_EQ(Smoke(no_image).status, TestStatus::kFailed);
}

TEST(SmokeCheckTest, ReportsWarningsBeforeAnEmptyDrawing) {
  RenderOutput output =
      Drawn({{.level = LogLevel::kWarn, .source = LogSource::kHarness, .message = "odd"}});
  output.metrics.vertices = 0;
  EXPECT_EQ(Smoke(output).message, "Logged 1 warning; the first: harness: odd");
}

}  // namespace
}  // namespace dsb::snapshot
