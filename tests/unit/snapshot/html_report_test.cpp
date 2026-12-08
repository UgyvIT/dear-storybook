#include "dsb/snapshot/html_report.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"

#include "markup_checker.h"
#include "sample_run.h"
#include "support/golden.h"
#include "support/temp_dir.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

using testing::IsWellFormed;
using testing::MarkupDialect;

bool Contains(std::string_view text, std::string_view part) {
  return text.find(part) != std::string_view::npos;
}

// Every src attribute of the page.
std::vector<std::string> Sources(const std::string& html) {
  static const std::regex kSource(R"re(src="([^"]*)")re");
  std::vector<std::string> sources;
  for (auto it = std::sregex_iterator(html.begin(), html.end(), kSource);
       it != std::sregex_iterator(); ++it) {
    sources.push_back((*it)[1].str());
  }
  return sources;
}

class HtmlReportTest : public ::testing::Test {
 protected:
  HtmlReportTest() { testing::WriteSampleImages(run_); }

  [[nodiscard]] fs::path ReportDir() const { return temp_.Path() / "report"; }

  // Writes the report of `run` and returns its page.
  [[nodiscard]] std::string Write(const TestRunResult& run) const {
    const Expected<void> written = WriteHtmlReport(run, ReportDir());
    EXPECT_TRUE(written) << (written ? std::string() : written.error().ToString());
    return ReadTextFile(ReportDir() / "index.html").value_or(std::string());
  }

  testing::TempDir temp_;
  TestRunResult run_ = testing::SampleRun(temp_.Path() / "evidence");
};

TEST_F(HtmlReportTest, MatchesTheGoldenReport) {
  const std::string html = Write(run_);
  EXPECT_TRUE(IsWellFormed(html, MarkupDialect::kHtml));
  EXPECT_TRUE(testing::MatchesGolden("snapshot/report.html", html));
}

TEST_F(HtmlReportTest, CopiesTheImagesToReview) {
  static_cast<void>(Write(run_));
  const fs::path images = ReportDir() / "images";
  for (const char* image : {"snap-label--default/light-compact-150.baseline.png",
                            "snap-label--default/light-compact-150.actual.png",
                            "snap-label--default/light-compact-150.diff.png",
                            "snap-label--themed/light-normal-100.actual.png",
                            "snap-label--new/dark-normal-100.baseline.png",
                            "snap-label--new/dark-normal-100.diff.png"}) {
    EXPECT_TRUE(fs::is_regular_file(images / image)) << image;
  }
}

TEST_F(HtmlReportTest, CopiesNothingElse) {
  static_cast<void>(Write(run_));
  const fs::path images = ReportDir() / "images";
  EXPECT_FALSE(fs::exists(images / "snap-label--themed" / "light-normal-100.baseline.png"));
  EXPECT_FALSE(fs::exists(images / "snap-label--tolerant"));
  EXPECT_FALSE(fs::exists(images / "snap-label--skipped"));
}

TEST_F(HtmlReportTest, CopiesTheImagesUnchanged) {
  static_cast<void>(Write(run_));
  const Expected<std::vector<std::uint8_t>> copy =
      ReadBinaryFile(ReportDir() / "images" / "snap-label--default" / "light-compact-150.diff.png");
  const Expected<std::vector<std::uint8_t>> source = ReadBinaryFile(run_.cases[4].diff_path);
  ASSERT_TRUE(copy);
  ASSERT_TRUE(source);
  EXPECT_EQ(*copy, *source);
}

// As `test --out <report>/images --html <report>` leaves the evidence.
TEST_F(HtmlReportTest, ShowsEvidenceThatIsInItsImagesFolderAlready) {
  TestCaseResult& changed = run_.cases[4];
  const fs::path in_place =
      ReportDir() / "images" / changed.story_id / (changed.mode_id + ".actual.png");
  fs::create_directories(in_place.parent_path());
  fs::copy_file(changed.actual_path, in_place);
  changed.actual_path = in_place;
  const Expected<std::vector<std::uint8_t>> before = ReadBinaryFile(in_place);
  const std::string html = Write(run_);
  EXPECT_TRUE(Contains(html, "images/snap-label--default/light-compact-150.actual.png"));
  const Expected<std::vector<std::uint8_t>> after = ReadBinaryFile(in_place);
  ASSERT_TRUE(before);
  ASSERT_TRUE(after);
  EXPECT_EQ(*after, *before);
}

TEST_F(HtmlReportTest, IsSelfContained) {
  const std::string html = Write(run_);
  EXPECT_FALSE(Contains(html, "http://"));
  EXPECT_FALSE(Contains(html, "https://"));
  EXPECT_FALSE(Contains(html, "<link"));
  EXPECT_FALSE(Contains(html, temp_.Path().generic_string()));
  const std::vector<std::string> sources = Sources(html);
  EXPECT_EQ(sources.size(), 6U);
  for (const std::string& source : sources) {
    EXPECT_TRUE(source.starts_with("images/")) << source;
    EXPECT_TRUE(fs::is_regular_file(ReportDir() / source)) << source;
  }
}

TEST_F(HtmlReportTest, EscapesWhatTheStoriesWrote) {
  const std::string html = Write(run_);
  EXPECT_TRUE(Contains(html, "Snap/Label/Warning &lt;draft&gt;"));
  EXPECT_TRUE(Contains(html, "careful with &lt;b&gt; &amp; &quot;quotes&quot;"));
  EXPECT_TRUE(Contains(html, "Kijelzők/Állapotcímke/Hosszú szöveg"));
  EXPECT_TRUE(Contains(html,
                       "bad\xEF\xBF\xBD"
                       "byte"));
  EXPECT_FALSE(Contains(html, "<b>"));
}

TEST_F(HtmlReportTest, PutsTheVerdictAndTotalsFirst) {
  const std::string html = Write(run_);
  EXPECT_TRUE(Contains(html, "<title>DearStorybook test report: 5 problems in 9 cases</title>"));
  EXPECT_TRUE(Contains(html, R"(<body class="no-js" data-problems="5">)"));
  EXPECT_TRUE(Contains(html, R"(<li class="badge missing-baseline">1 missing baseline</li>)"));
  EXPECT_TRUE(Contains(html, R"(<li class="badge error">1 error</li>)"));
  EXPECT_FALSE(Contains(html, "stopped at the first problem"));
}

TEST_F(HtmlReportTest, CountsInPlainWords) {
  TestRunResult run;
  for (const std::size_t i : {2U, 2U, 5U, 5U}) {
    run.Add(run_.cases[i]);
  }
  const std::string html = Write(run);
  EXPECT_TRUE(Contains(html, R"(<li class="badge missing-baseline">2 missing baselines</li>)"));
  EXPECT_TRUE(Contains(html, R"(<li class="badge error">2 errors</li>)"));
  EXPECT_TRUE(Contains(html, R"(<li class="badge passed zero">0 passed</li>)"));
  EXPECT_TRUE(Contains(html, "4 problems in 4 cases"));
}

TEST_F(HtmlReportTest, SaysWhenFailFastStoppedTheRun) {
  run_.stopped_early = true;
  EXPECT_TRUE(Contains(Write(run_), "stopped at the first problem (fail-fast)"));
}

TEST_F(HtmlReportTest, ShowsAnEvidenceFileThatIsGoneAsUnavailable) {
  ASSERT_TRUE(fs::remove(run_.cases[4].actual_path));
  const std::string html = Write(run_);
  EXPECT_TRUE(IsWellFormed(html, MarkupDialect::kHtml));
  EXPECT_TRUE(Contains(html, "Image not available"));
  EXPECT_EQ(Sources(html).size(), 5U);
}

TEST_F(HtmlReportTest, ReportsAPassingRun) {
  TestRunResult run;
  run.Add(run_.cases[0]);
  const std::string html = Write(run);
  EXPECT_TRUE(IsWellFormed(html, MarkupDialect::kHtml));
  EXPECT_TRUE(Contains(html, R"(<p class="verdict ok">1 case passed</p>)"));
  EXPECT_TRUE(Contains(html, R"(data-problems="0")"));
}

// Skipped and updated cases are no problem, but they did not pass either.
TEST_F(HtmlReportTest, CallsARunWithSkippedCasesFreeOfProblemsNotPassed) {
  TestRunResult run;
  run.Add(run_.cases[0]);
  TestCaseResult skipped = run_.cases[0];
  skipped.status = TestStatus::kSkipped;
  run.Add(skipped);
  const std::string html = Write(run);
  EXPECT_TRUE(Contains(html, R"(<p class="verdict ok">No problems in 2 cases</p>)"));
  EXPECT_FALSE(Contains(html, "passed</p>"));
}

TEST_F(HtmlReportTest, ReportsAnEmptyRun) {
  const std::string html = Write(TestRunResult{});
  EXPECT_TRUE(IsWellFormed(html, MarkupDialect::kHtml));
  EXPECT_TRUE(Contains(html, "No cases ran."));
  EXPECT_FALSE(Contains(html, "<section"));
}

TEST_F(HtmlReportTest, CopiesNothingForIdsThatAreNotFileNames) {
  TestRunResult run;
  TestCaseResult crafted = run_.cases[4];
  crafted.story_id = "../escaped";
  run.Add(crafted);
  const std::string html = Write(run);
  EXPECT_TRUE(IsWellFormed(html, MarkupDialect::kHtml));
  EXPECT_TRUE(Sources(html).empty());
  EXPECT_FALSE(fs::exists(ReportDir() / "escaped"));
  EXPECT_FALSE(fs::exists(ReportDir() / "images"));
}

TEST_F(HtmlReportTest, FailsWhenTheDirectoryCannotBeWritten) {
  ASSERT_TRUE(WriteFileAtomic(ReportDir(), std::string_view("a file, not a folder")));
  const Expected<void> written = WriteHtmlReport(run_, ReportDir());
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
}

TEST_F(HtmlReportTest, FailsWhenAnImageCannotBeCopied) {
  ASSERT_TRUE(WriteFileAtomic(ReportDir() / "images", std::string_view("a file, not a folder")));
  const Expected<void> written = WriteHtmlReport(run_, ReportDir());
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
  EXPECT_FALSE(fs::exists(ReportDir() / "index.html"));
}

// A folder where one image goes: that copy fails, and the error names the image and where it
// was to go.
TEST_F(HtmlReportTest, SaysWhichImageCouldNotBeCopied) {
  const TestCaseResult& changed = run_.cases[4];
  const fs::path target =
      ReportDir() / "images" / changed.story_id / (changed.mode_id + ".actual.png");
  fs::create_directories(target);
  const Expected<void> written = WriteHtmlReport(run_, ReportDir());
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
  EXPECT_TRUE(Contains(written.error().message, changed.actual_path.generic_string()))
      << written.error().message;
  EXPECT_EQ(written.error().context, target.generic_string());
  EXPECT_FALSE(fs::exists(ReportDir() / "index.html"));
}

}  // namespace
}  // namespace dsb::snapshot
