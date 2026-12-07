#include "support/golden.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/base/file_io.h"
#include "dsb/base/strings.h"

namespace dsb::testing {
namespace {

// The lines of a text; a final newline ends the last line rather than starting an empty one.
std::vector<std::string_view> Lines(std::string_view text) {
  std::vector<std::string_view> lines = Split(text, '\n');
  if (!lines.empty() && lines.back().empty()) {
    lines.pop_back();
  }
  return lines;
}

// Describes the first line where the texts differ.
std::string FirstDifference(std::string_view expected, std::string_view actual) {
  const std::vector<std::string_view> expected_lines = Lines(expected);
  const std::vector<std::string_view> actual_lines = Lines(actual);
  const std::size_t count = std::max(expected_lines.size(), actual_lines.size());
  for (std::size_t i = 0; i < count; ++i) {
    const std::string_view want = i < expected_lines.size() ? expected_lines[i] : "<end of file>";
    const std::string_view got = i < actual_lines.size() ? actual_lines[i] : "<end of file>";
    if (want != got) {
      return std::format("  first difference at line {}:\n    expected: {}\n    actual:   {}\n",
                         i + 1, want, got);
    }
  }
  return "  the texts differ only in their final newline\n";
}

}  // namespace

std::filesystem::path GoldenDirectory() {
  return DSB_GOLDEN_DIR;
}

std::filesystem::path GoldenActualDirectory() {
  return DSB_GOLDEN_ACTUAL_DIR;
}

bool UpdatingGoldens() {
  const char* value = std::getenv("DSB_UPDATE_GOLDEN");  // NOLINT(concurrency-mt-unsafe)
  return value != nullptr && std::string_view(value) == "1";
}

::testing::AssertionResult MatchesGolden(std::string_view relative_path, std::string_view actual) {
  const std::filesystem::path golden = GoldenDirectory() / relative_path;
  if (UpdatingGoldens()) {
    if (auto written = WriteFileAtomic(golden, actual); !written) {
      return ::testing::AssertionFailure() << written.error().ToString();
    }
    return ::testing::AssertionSuccess() << "updated " << golden.string();
  }

  const Expected<std::string> expected = ReadTextFile(golden);
  if (!expected) {
    return ::testing::AssertionFailure()
           << "Golden file missing: " << golden.string()
           << "\n  run the tests with DSB_UPDATE_GOLDEN=1 to create it, then review it";
  }
  if (*expected == actual) {
    return ::testing::AssertionSuccess();
  }

  const std::filesystem::path actual_path = GoldenActualDirectory() / relative_path;
  const Expected<void> saved = WriteFileAtomic(actual_path, actual);
  return ::testing::AssertionFailure()
         << "Golden mismatch: " << golden.string() << "\n"
         << FirstDifference(*expected, actual)
         << (saved ? "  actual output written to " + actual_path.string() + "\n" : std::string())
         << "  run the tests with DSB_UPDATE_GOLDEN=1 to accept the new output";
}

}  // namespace dsb::testing
