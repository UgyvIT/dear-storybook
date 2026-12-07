#include "sample_run.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/image/image.h"
#include "dsb/image/ops.h"
#include "dsb/image/png.h"

namespace dsb::testing {
namespace {

using snapshot::TestCaseResult;
using snapshot::TestKind;
using snapshot::TestStatus;

TestCaseResult Case(std::string story_id, std::string story_path, std::string mode_id,
                    TestKind kind, TestStatus status, double duration_ms) {
  TestCaseResult c;
  c.story_id = std::move(story_id);
  c.story_path = std::move(story_path);
  c.mode = mode_id.empty() ? std::string() : "mode " + mode_id;
  c.mode_id = std::move(mode_id);
  c.kind = kind;
  c.status = status;
  c.duration_ms = duration_ms;
  c.metrics = {.vertices = 120,
               .indices = 180,
               .draw_commands = 2,
               .draw_lists = 1,
               .render_time_us = 250,
               .image_width = 64,
               .image_height = 32};
  return c;
}

std::filesystem::path Evidence(const std::filesystem::path& root, std::string_view folder,
                               const TestCaseResult& c, std::string_view suffix) {
  return root / folder / c.story_id / (c.mode_id + std::string(suffix));
}

void AddSnapshotCases(snapshot::TestRunResult& run, const std::filesystem::path& root) {
  TestCaseResult changed = Case("snap-label--default", "Snap/Label/Default", "light-compact-150",
                                TestKind::kSnapshot, TestStatus::kFailed, 3.5);
  changed.message = "12 pixels differ (0.58% of 2048); 0 allowed";
  changed.diff = {.diff_pixels = 12, .total_pixels = 2048, .diff_ratio = 12.0 / 2048.0};
  changed.baseline_path = Evidence(root, "baselines", changed, ".png");
  changed.actual_path = Evidence(root, "dsb-out", changed, ".actual.png");
  changed.diff_path = Evidence(root, "dsb-out", changed, ".diff.png");
  run.Add(changed);

  TestCaseResult missing = Case("snap-label--themed", "Snap/Label/Themed", "light-normal-100",
                                TestKind::kSnapshot, TestStatus::kMissingBaseline, 2.0);
  missing.message = "No baseline yet: review the actual image and accept it as the baseline";
  missing.baseline_path = Evidence(root, "baselines", missing, ".png");
  missing.actual_path = Evidence(root, "dsb-out", missing, ".actual.png");
  run.Add(missing);

  TestCaseResult tolerated = Case("snap-label--tolerant", "Snap/Label/Tolerant", "dark-normal-100",
                                  TestKind::kSnapshot, TestStatus::kPassed, 1.0);
  tolerated.message = "Within tolerance: 3 pixels differ (0.15% of 2048); 40 allowed";
  tolerated.baseline_path = Evidence(root, "baselines", tolerated, ".png");
  run.Add(tolerated);

  TestCaseResult updated = Case("snap-label--new", "Snap/Label/New", "dark-normal-100",
                                TestKind::kSnapshot, TestStatus::kUpdated, 1.5);
  updated.message = "Baseline updated: 5 pixels differ (0.24% of 2048); 0 allowed";
  updated.baseline_path = Evidence(root, "baselines", updated, ".png");
  updated.diff_path = Evidence(root, "dsb-out", updated, ".diff.png");
  run.Add(updated);

  TestCaseResult skipped = Case("snap-label--skipped", "Snap/Label/Skipped", "dark-normal-100",
                                TestKind::kSnapshot, TestStatus::kSkipped, 0.0);
  skipped.message = R"(Animated: "spinner" & 'dots' <b>)";
  run.Add(skipped);
}

void AddSmokeCases(snapshot::TestRunResult& run) {
  run.Add(Case("kijelzok-allapotcimke--hosszu-szoveg", "Kijelzők/Állapotcímke/Hosszú szöveg",
               "dark-normal-100", TestKind::kSmoke, TestStatus::kPassed, 10.25));

  TestCaseResult warned = Case("snap-label--warning", "Snap/Label/Warning <draft>",
                               "dark-normal-100", TestKind::kSmoke, TestStatus::kFailed, 8.0);
  warned.message = "Logged 2 warnings; the first: story: careful with <b> & \"quotes\"";
  warned.metrics.warning_count = 2;
  warned.logs = {{.level = LogLevel::kInfo,
                  .source = harness::LogSource::kStory,
                  .message = "rendered",
                  .frame = 0},
                 {.level = LogLevel::kWarn,
                  .source = harness::LogSource::kStory,
                  .message = "careful with <b> & \"quotes\"",
                  .frame = 1},
                 {.level = LogLevel::kWarn,
                  .source = harness::LogSource::kImGuiError,
                  .message = "Missing PopID()\nin window 'story'",
                  .frame = 2}};
  run.Add(warned);

  TestCaseResult broken = Case("snap-label--misconfigured", "Snap/Label/Misconfigured", "",
                               TestKind::kSmoke, TestStatus::kError, 0.0);
  broken.mode = "sepia";
  broken.metrics = {};  // nothing was rendered
  broken.message = "Cannot read the story's modes: Unknown word 'sepia' (valid: dark, light)";
  run.Add(broken);

  TestCaseResult hostile = Case("snap-label--throwing", "Snap/Label/Throwing", "dark-normal-100",
                                TestKind::kSmoke, TestStatus::kFailed, 4.0);
  hostile.message =
      "The story failed to render: The story threw: bad\x01"
      "byte \xFF\xFE end";
  run.Add(hostile);
}

Image SampleImage(std::size_t index) {
  const auto shade = static_cast<std::uint8_t>(40 + (index * 37) % 180);
  Image image(64, 32, {.r = 0x15, .g = 0x18, .b = 0x21, .a = 255});
  Fill(image, {.x = 8, .y = 8, .width = 48, .height = 16},
       {.r = shade, .g = 0x8C, .b = 0xFF, .a = 255});
  return image;
}

}  // namespace

snapshot::TestRunResult SampleRun(const std::filesystem::path& root) {
  snapshot::TestRunResult run;
  AddSmokeCases(run);
  AddSnapshotCases(run, root);
  run.duration_ms = 1234.5;
  return run;
}

void WriteSampleImages(const snapshot::TestRunResult& run) {
  std::size_t index = 0;
  for (const TestCaseResult& c : run.cases) {
    for (const std::filesystem::path* path : {&c.baseline_path, &c.actual_path, &c.diff_path}) {
      if (!path->empty()) {
        EXPECT_TRUE(WritePngFile(*path, SampleImage(index++)));
      }
    }
  }
}

}  // namespace dsb::testing
