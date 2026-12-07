#include "runner_fixture.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

#include "dsb/harness/render_story.h"

namespace dsb::snapshot {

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
  ASSERT_GT(recorded.updated, 0);
  ASSERT_TRUE(recorded.Succeeded());
}

void RunnerTest::Tamper(std::string_view story_id, std::string_view mode_id,
                        const Rect& area) const {
  const SnapshotStore store(BaselineDir());
  Expected<Image> baseline = store.Load(story_id, mode_id);
  ASSERT_TRUE(baseline) << baseline.error().ToString();
  ASSERT_EQ(Intersect(area, baseline->Bounds()), area);
  for (int y = area.y; y < area.Bottom(); ++y) {
    for (int x = area.x; x < area.Right(); ++x) {
      Rgba8& pixel = baseline->At(x, y);
      pixel = {.r = static_cast<std::uint8_t>(255 - pixel.r),
               .g = static_cast<std::uint8_t>(255 - pixel.g),
               .b = static_cast<std::uint8_t>(255 - pixel.b),
               .a = 255};
    }
  }
  ASSERT_TRUE(store.Save(story_id, mode_id, *baseline));
}

Image RunnerTest::Rendered(std::string_view story_id) const {
  const Expected<harness::RenderOutput> output =
      harness::RenderStory({.story = &stories_.Story(story_id)});
  EXPECT_TRUE(output);
  return output ? output->image : Image{};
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
