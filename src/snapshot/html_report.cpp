#include "dsb/snapshot/html_report.h"

#include <filesystem>
#include <utility>
#include <vector>

#include "dsb/base/file_io.h"

#include "html_page.h"
#include "report_images.h"

namespace dsb::snapshot {

Expected<void> WriteHtmlReport(const TestRunResult& result,
                               const std::filesystem::path& directory) {
  if (Expected<void> created = EnsureDirectory(directory); !created) {
    return created;
  }
  Expected<std::vector<CaseImages>> images = CopyReportImages(result, directory);
  if (!images) {
    return Unexpected(std::move(images).error());
  }
  return WriteFileAtomic(directory / "index.html", RenderReportPage(result, *images));
}

}  // namespace dsb::snapshot
