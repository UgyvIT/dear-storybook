#include "dsb/snapshot/junit_report.h"

#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"

#include "markup_checker.h"
#include "runner_fixture.h"
#include "sample_run.h"
#include "support/golden.h"
#include "support/temp_dir.h"

namespace dsb::snapshot {
namespace {

using testing::IsWellFormed;
using testing::MarkupDialect;

bool Contains(std::string_view text, std::string_view part) {
  return text.find(part) != std::string_view::npos;
}

TEST(JUnitReportTest, MatchesTheGoldenReport) {
  const std::string xml = JUnitXml(testing::SampleRun());
  EXPECT_TRUE(IsWellFormed(xml, MarkupDialect::kXml));
  EXPECT_TRUE(testing::MatchesGolden("snapshot/junit.xml", xml));
}

TEST(JUnitReportTest, CountsMissingBaselinesAsFailuresAndUpdatesAsPasses) {
  const std::string xml = JUnitXml(testing::SampleRun());
  EXPECT_TRUE(Contains(
      xml, R"(<testsuites name="DearStorybook" tests="9" failures="4" errors="1" skipped="1")"))
      << xml;
  EXPECT_TRUE(Contains(xml, R"(<testsuite name="smoke" tests="4" failures="2" errors="1")"));
  EXPECT_TRUE(Contains(xml, R"(<testsuite name="snapshot" tests="5" failures="2" errors="0")"));
}

TEST(JUnitReportTest, EscapesWhatTheStoriesWrote) {
  const std::string xml = JUnitXml(testing::SampleRun());
  EXPECT_TRUE(Contains(xml, "careful with &lt;b&gt; &amp; &quot;quotes&quot;"));
  EXPECT_TRUE(Contains(xml,
                       "bad\xEF\xBF\xBD"
                       "byte \xEF\xBF\xBD\xEF\xBF\xBD end"));
  EXPECT_FALSE(Contains(xml, "<b>"));
  EXPECT_TRUE(Contains(xml, "Missing PopID()\nin window"));
  EXPECT_TRUE(Contains(
      xml, R"(<skipped message="Animated: &quot;spinner&quot; &amp; &#39;dots&#39; &lt;b&gt;"/>)"));
}

TEST(JUnitReportTest, WritesAnEmptyRun) {
  const std::string xml = JUnitXml(TestRunResult{});
  EXPECT_TRUE(IsWellFormed(xml, MarkupDialect::kXml));
  EXPECT_EQ(
      xml,
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      R"(<testsuites name="DearStorybook" tests="0" failures="0" errors="0" skipped="0" time="0.000">)"
      "\n</testsuites>\n");
}

TEST(JUnitReportTest, NamesCasesByModeOrTheirUnreadableModes) {
  const std::string xml = JUnitXml(testing::SampleRun());
  EXPECT_TRUE(Contains(xml, R"(<testcase name="sepia" classname="snap-label--misconfigured")"));
  EXPECT_TRUE(
      Contains(xml, R"(<testcase name="light-compact-150" classname="snap-label--default")"));
}

TEST(JUnitReportTest, WritesTheReportToAFile) {
  const testing::TempDir temp;
  const std::filesystem::path path = temp.Path() / "reports" / "junit.xml";
  const TestRunResult run = testing::SampleRun();
  ASSERT_TRUE(WriteJUnit(run, path));
  const Expected<std::string> written = ReadTextFile(path);
  ASSERT_TRUE(written);
  EXPECT_EQ(*written, JUnitXml(run));
}

TEST(JUnitReportTest, ReportsAFileThatCannotBeWritten) {
  const testing::TempDir temp;
  ASSERT_TRUE(WriteFileAtomic(temp.Path() / "reports", std::string_view("a file")));
  const Expected<void> written = WriteJUnit(TestRunResult{}, temp.Path() / "reports" / "j.xml");
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
}

// A real run over the fixture stories: every status the runner produces, well-formed.
TEST_F(RunnerTest, ReportsARealRunAsWellFormedJUnit) {
  Record("snap-badge--default");
  const TestRunResult result = Run("snap-*");
  const std::string xml = JUnitXml(result);
  EXPECT_TRUE(IsWellFormed(xml, MarkupDialect::kXml));
  EXPECT_TRUE(Contains(xml, R"(<testcase name="dark-normal-100" classname="snap-badge--default")"));
  EXPECT_TRUE(Contains(xml, "type=\"missing-baseline\""));
  EXPECT_TRUE(Contains(xml, "[warn] story: careful (frame 0)"));
}

}  // namespace
}  // namespace dsb::snapshot
