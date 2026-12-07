#include "test_images.h"

#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "dsb/image/ops.h"
#include "dsb/image/png.h"

#include "image_content.h"

namespace dsb::mcp_tools {
namespace {

using snapshot::TestCaseResult;
using snapshot::TestKind;
using snapshot::TestStatus;

struct CaseImage {
  std::string caption;
  Image image;
};

std::optional<CaseImage> ImageOf(const TestCaseResult& test,
                                 const services::WorkbenchService& service) {
  if (test.kind != TestKind::kSnapshot) {
    return std::nullopt;
  }
  if (test.status == TestStatus::kFailed) {
    Expected<services::DiffReport> report =
        service.Diff({.story = test.story_id, .mode = test.mode});
    if (!report) {
      return std::nullopt;
    }
    return CaseImage{
        .caption = std::format("{} in {}: baseline, actual and diff", test.story_id, test.mode),
        .image = std::move(report->triptych)};
  }
  if (test.status == TestStatus::kMissingBaseline && !test.actual_path.empty()) {
    Expected<Image> actual = ReadPngFile(test.actual_path);
    if (!actual) {
      return std::nullopt;
    }
    return CaseImage{.caption = std::format("{} in {}: no baseline yet; this is how it looks now",
                                            test.story_id, test.mode),
                     .image = std::move(actual).value()};
  }
  return std::nullopt;
}

}  // namespace

std::vector<mcp::ContentBlock> FailureImages(const snapshot::TestRunResult& result,
                                             const services::WorkbenchService& service,
                                             std::size_t limit) {
  std::vector<mcp::ContentBlock> blocks;
  std::size_t images = 0;
  for (const TestCaseResult& test : result.cases) {
    if (images == limit) {
      break;
    }
    std::optional<CaseImage> picture = ImageOf(test, service);
    if (!picture) {
      continue;
    }
    Expected<mcp::ContentBlock> png =
        PngBlock(DownscaleToFit(picture->image, service.Config().mcp_image_max_side));
    if (!png) {
      continue;
    }
    blocks.push_back(mcp::ContentBlock::Text(std::move(picture->caption)));
    blocks.push_back(std::move(png).value());
    ++images;
  }
  return blocks;
}

}  // namespace dsb::mcp_tools
