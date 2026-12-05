#pragma once

#include <filesystem>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb::testing {

/// Compares generated text with a reviewed golden file under tests/golden/:
///
///     EXPECT_TRUE(MatchesGolden("schema/badge.json", DumpJsonPretty(schema)));
///
/// On a mismatch the failure shows the first differing line and writes the actual text under
/// the build tree (golden-actual/) for a side-by-side diff. Running the tests with the
/// environment variable DSB_UPDATE_GOLDEN=1 rewrites the golden files instead; review the
/// changes with `git diff` before committing them.
[[nodiscard]] ::testing::AssertionResult MatchesGolden(std::string_view relative_path,
                                                       std::string_view actual);

/// The directory holding the golden files (tests/golden in the source tree).
[[nodiscard]] std::filesystem::path GoldenDirectory();

/// Where mismatching actual outputs are written (golden-actual/ in the build tree).
[[nodiscard]] std::filesystem::path GoldenActualDirectory();

/// True when DSB_UPDATE_GOLDEN=1 is set.
[[nodiscard]] bool UpdatingGoldens();

}  // namespace dsb::testing
