// White-box units of the HTML report: which images a case shows, and how a case is drawn.

#include "html_case.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "markup_checker.h"
#include "report_images.h"

namespace dsb::snapshot {
namespace {

bool Contains(std::string_view text, std::string_view part) {
  return text.find(part) != std::string_view::npos;
}

TestCaseResult SnapshotCase(TestStatus status) {
  TestCaseResult c;
  c.story_id = "snap-label--default";
  c.story_path = "Snap/Label/Default";
  c.mode_id = "dark-normal-100";
  c.mode = "dark,normal,100";
  c.kind = TestKind::kSnapshot;
  c.status = status;
  c.baseline_path = "b.png";
  c.actual_path = "a.png";
  c.diff_path = "d.png";
  return c;
}

// The roles a case shows, as "baseline actual diff".
std::string Shown(const TestCaseResult& c) {
  std::string shown;
  for (const ImageRole role : kImageRoles) {
    if (ShowsImage(c, role)) {
      shown += shown.empty() ? "" : " ";
      shown += ImageRoleName(role);
    }
  }
  return shown;
}

// One case drawn as a stand-alone, checkable document.
std::string Drawn(const TestCaseResult& c, const CaseImages& images = {}) {
  std::string html = "<!DOCTYPE html><div>";
  AppendCaseHtml(html, c, images);
  return html + "</div>";
}

TEST(ReportImagesTest, ShowsWhatThereIsToReview) {
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kFailed)), "baseline actual diff");
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kMissingBaseline)), "actual");
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kUpdated)), "baseline actual diff");
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kPassed)), "");
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kSkipped)), "");
}

// A baseline that cannot be read leaves its case in error, with the actual image written to
// review instead; the report used to leave it out. A story that failed has none to show.
TEST(ReportImagesTest, ShowsTheActualImageOfACaseInError) {
  TestCaseResult unreadable = SnapshotCase(TestStatus::kError);
  unreadable.diff_path.clear();
  EXPECT_EQ(Shown(unreadable), "actual");
  TestCaseResult failed = unreadable;
  failed.actual_path.clear();
  EXPECT_EQ(Shown(failed), "");
}

// A baseline that differed and could not be updated: compared, so the case shows what changed
// as a failed one does.
TEST(ReportImagesTest, ShowsWhatChangedInACaseWhoseBaselineCouldNotBeUpdated) {
  EXPECT_EQ(Shown(SnapshotCase(TestStatus::kError)), "baseline actual diff");
}

TEST(ReportImagesTest, ShowsOnlyImagesTheCaseNames) {
  TestCaseResult updated = SnapshotCase(TestStatus::kUpdated);
  updated.actual_path.clear();
  EXPECT_EQ(Shown(updated), "baseline diff");
  TestCaseResult smoke = SnapshotCase(TestStatus::kFailed);
  smoke.kind = TestKind::kSmoke;
  EXPECT_EQ(Shown(smoke), "");
}

TEST(ReportImagesTest, NamesEveryRole) {
  EXPECT_EQ(ImageRoleName(ImageRole::kBaseline), "baseline");
  EXPECT_EQ(ImageRoleName(ImageRole::kActual), "actual");
  EXPECT_EQ(ImageRoleName(ImageRole::kDiff), "diff");
  const TestCaseResult c = SnapshotCase(TestStatus::kFailed);
  EXPECT_EQ(EvidenceFile(c, ImageRole::kBaseline), "b.png");
  EXPECT_EQ(EvidenceFile(c, ImageRole::kActual), "a.png");
  EXPECT_EQ(EvidenceFile(c, ImageRole::kDiff), "d.png");
}

TEST(HtmlCaseTest, FormatsDurations) {
  EXPECT_EQ(FormatDuration(0.0), "0.0 ms");
  EXPECT_EQ(FormatDuration(3.46), "3.5 ms");
  EXPECT_EQ(FormatDuration(999.9), "999.9 ms");
  EXPECT_EQ(FormatDuration(999.96), "1.00 s");
  EXPECT_EQ(FormatDuration(1234.5), "1.23 s");
}

TEST(HtmlCaseTest, LabelsEveryStatus) {
  EXPECT_EQ(StatusLabel(TestStatus::kPassed), "Passed");
  EXPECT_EQ(StatusLabel(TestStatus::kFailed), "Failed");
  EXPECT_EQ(StatusLabel(TestStatus::kMissingBaseline), "Missing baseline");
  EXPECT_EQ(StatusLabel(TestStatus::kUpdated), "Updated");
  EXPECT_EQ(StatusLabel(TestStatus::kSkipped), "Skipped");
  EXPECT_EQ(StatusLabel(TestStatus::kError), "Error");
}

TEST(HtmlCaseTest, StartsSeveralImagesSideBySideWithAToggle) {
  CaseImages images;
  images.urls = {"images/b.png", "images/a.png", "images/d.png"};
  const std::string html = Drawn(SnapshotCase(TestStatus::kFailed), images);
  EXPECT_TRUE(testing::IsWellFormed(html, testing::MarkupDialect::kHtml));
  EXPECT_TRUE(Contains(html, R"(<div class="evidence" data-view="side">)"));
  EXPECT_TRUE(Contains(html, R"(data-view="diff" aria-pressed="false">Diff</button>)"));
  EXPECT_TRUE(Contains(html, R"(data-view="side" aria-pressed="true">Side by side</button>)"));
  EXPECT_TRUE(Contains(html, R"(<img src="images/a.png" alt="Actual of Snap/Label/Default in )"
                             R"(dark-normal-100" loading="lazy">)"));
  EXPECT_TRUE(Contains(html, R"(<article class="case problem" data-status="failed">)"));
}

TEST(HtmlCaseTest, ShowsASingleImageWithoutAToggle) {
  CaseImages images;
  images.urls = {"", "images/a.png", ""};
  const std::string html = Drawn(SnapshotCase(TestStatus::kMissingBaseline), images);
  EXPECT_TRUE(Contains(html, R"(<div class="evidence" data-view="actual">)"));
  EXPECT_FALSE(Contains(html, "<button"));
}

TEST(HtmlCaseTest, CallsAnUpdatedBaselineNew) {
  const std::string html = Drawn(SnapshotCase(TestStatus::kUpdated));
  EXPECT_TRUE(Contains(html, "<figcaption>New baseline</figcaption>"));
  EXPECT_TRUE(Contains(html, "Image not available"));
  EXPECT_TRUE(Contains(html, R"(<article class="case" data-status="updated">)"));
}

TEST(HtmlCaseTest, OpensTheLogOfAFailedCase) {
  TestCaseResult smoke = SnapshotCase(TestStatus::kFailed);
  smoke.kind = TestKind::kSmoke;
  smoke.logs = {{.level = LogLevel::kWarn, .source = harness::LogSource::kStory, .message = "x"}};
  EXPECT_TRUE(Contains(Drawn(smoke), R"(<details open=""><summary>Log (1 entry)</summary>)"));
  smoke.status = TestStatus::kPassed;
  EXPECT_TRUE(Contains(Drawn(smoke), "<details><summary>Log (1 entry)</summary>"));
  EXPECT_TRUE(Contains(Drawn(smoke), R"(<span class="log-warn">[warn] story: x (frame 0)</span>)"));
}

TEST(HtmlCaseTest, ShowsMetricsOnlyForRenderedCases) {
  TestCaseResult c = SnapshotCase(TestStatus::kPassed);
  EXPECT_FALSE(Contains(Drawn(c), "class=\"metrics\""));
  c.metrics = {.vertices = 8,
               .draw_commands = 2,
               .render_time_us = 1500,
               .image_width = 40,
               .image_height = 20};
  EXPECT_TRUE(Contains(Drawn(c),
                       "40\u00D720 px \u00B7 8 vertices \u00B7 2 draw commands "
                       "\u00B7 1.50 ms render"));
  c.metrics = {
      .vertices = 1, .draw_commands = 1, .render_time_us = 12, .image_width = 4, .image_height = 4};
  EXPECT_TRUE(Contains(Drawn(c),
                       "4\u00D74 px \u00B7 1 vertex \u00B7 1 draw command "
                       "\u00B7 12 \u00B5s render"));
}

}  // namespace
}  // namespace dsb::snapshot
