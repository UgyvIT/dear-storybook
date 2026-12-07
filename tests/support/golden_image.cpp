#include "support/golden_image.h"

#include <filesystem>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/image/diff.h"
#include "dsb/image/png.h"

#include "support/golden.h"

namespace dsb::testing {
namespace {

std::filesystem::path WithSuffix(std::filesystem::path path, std::string_view suffix) {
  path.replace_extension(std::string(suffix) + ".png");
  return path;
}

std::string SaveForReview(std::string_view relative_path, const Image& actual, const Image& diff) {
  const std::filesystem::path base = GoldenActualDirectory() / relative_path;
  const std::filesystem::path actual_path = WithSuffix(base, ".actual");
  const std::filesystem::path diff_path = WithSuffix(base, ".diff");
  std::string saved = "\n  actual: " + actual_path.string();
  if (!WritePngFile(actual_path, actual)) {
    saved += " (could not be written)";
  }
  if (!diff.Empty()) {
    saved += "\n  diff:   " + diff_path.string();
    if (!WritePngFile(diff_path, diff)) {
      saved += " (could not be written)";
    }
  }
  return saved;
}

}  // namespace

::testing::AssertionResult MatchesGoldenImage(std::string_view relative_path, const Image& actual) {
  const std::filesystem::path golden = GoldenDirectory() / relative_path;
  if (UpdatingGoldens()) {
    if (auto written = WritePngFile(golden, actual); !written) {
      return ::testing::AssertionFailure() << written.error().ToString();
    }
    return ::testing::AssertionSuccess() << "updated " << golden.string();
  }
  const Expected<Image> expected = ReadPngFile(golden);
  if (!expected) {
    return ::testing::AssertionFailure()
           << "Golden image missing: " << golden.string()
           << "\n  run the tests with DSB_UPDATE_GOLDEN=1 to create it, then look at it"
           << SaveForReview(relative_path, actual, {});
  }
  const DiffResult diff =
      Compare(*expected, actual, {.threshold = 0.0, .ignore_antialiasing = false});
  if (diff.identical) {
    return ::testing::AssertionSuccess();
  }
  ::testing::AssertionResult failure = ::testing::AssertionFailure();
  failure << "Golden image mismatch: " << golden.string() << "\n  ";
  if (diff.size_mismatch) {
    failure << "size " << actual.Width() << "x" << actual.Height() << " instead of "
            << expected->Width() << "x" << expected->Height() << "; ";
  }
  failure << diff.diff_pixels << " of " << diff.total_pixels << " pixels differ, within x "
          << diff.diff_bounds.x << ".." << diff.diff_bounds.Right() - 1 << ", y "
          << diff.diff_bounds.y << ".." << diff.diff_bounds.Bottom() - 1;
  return failure << SaveForReview(relative_path, actual, diff.diff_image);
}

}  // namespace dsb::testing
