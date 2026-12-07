#include "runner_fixture.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

#include "dsb/harness/render_story.h"

#include "support/expected_access.h"

namespace dsb::snapshot {
namespace {

// Throws, which ends the test with `what`, where an ASSERT in a helper ends only the helper and
// leaves the test to fail again on what it did not prepare.
void Require(bool holds, const std::string& what) {
  if (!holds) {
    throw std::runtime_error(what);
  }
}

}  // namespace

TestRunner RunnerTest::Runner(DiffOptions defaults) const {
  return {stories_.All(), nullptr, SnapshotStore(BaselineDir()), defaults};
}

TestRunOptions RunnerTest::Options(std::string filter) const {
  TestRunOptions options;
  options.filter = std::move(filter);
  options.output_dir = OutputDir();
  return options;
}

TestRunResult RunnerTest::Run(const TestRunOptions& options) const {
  return Runner().Run(options);
}

TestRunResult RunnerTest::Run(std::string filter) const {
  return Run(Options(std::move(filter)));
}

void RunnerTest::Record(std::string filter) const {
  TestRunOptions options = Options(std::move(filter));
  options.update_baselines = true;
  options.kinds = {TestKind::kSnapshot};
  const TestRunResult recorded = Run(options);
  Require(recorded.updated > 0 && recorded.Succeeded(),
          std::format("recording '{}' updated {} baselines and {}", options.filter,
                      recorded.updated, recorded.Succeeded() ? "succeeded" : "failed"));
}

void RunnerTest::Tamper(std::string_view story_id, std::string_view mode_id,
                        const Rect& area) const {
  const SnapshotStore store(BaselineDir());
  Image baseline = testing::ValueOf(store.Load(story_id, mode_id));
  Require(Intersect(area, baseline.Bounds()) == area,
          std::format("the area to tamper with is not inside the baseline of {}", story_id));
  for (int y = area.y; y < area.Bottom(); ++y) {
    for (int x = area.x; x < area.Right(); ++x) {
      Rgba8& pixel = baseline.At(x, y);
      pixel = {.r = static_cast<std::uint8_t>(255 - pixel.r),
               .g = static_cast<std::uint8_t>(255 - pixel.g),
               .b = static_cast<std::uint8_t>(255 - pixel.b),
               .a = 255};
    }
  }
  if (const Expected<void> saved = store.Save(story_id, mode_id, baseline); !saved) {
    throw std::runtime_error(saved.error().ToString());
  }
}

Image RunnerTest::Rendered(std::string_view story_id) const {
  return testing::ValueOf(harness::RenderStory({.story = &stories_.Story(story_id)})).image;
}

TestCaseResult RunnerTest::Case(const TestRunResult& result, std::string_view story_id,
                                TestKind kind, std::string_view mode_id) {
  const auto found = std::ranges::find_if(result.cases, [&](const TestCaseResult& c) {
    return c.story_id == story_id && c.kind == kind && c.mode_id == mode_id;
  });
  if (found == result.cases.end()) {
    ADD_FAILURE() << "no " << TestKindName(kind) << " case of " << story_id << " in " << mode_id;
    return {};
  }
  return *found;
}

}  // namespace dsb::snapshot
