#include "dsb/services/conventions.h"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include "dsb/base/file_io.h"

#include "conventions_text.h"

namespace dsb::services {

std::string_view ComponentContractMarkdown() noexcept {
  return kComponentContract;
}

std::string ConventionsMarkdown(const std::filesystem::path& conventions_file) {
  std::string markdown(kComponentContract);
  if (conventions_file.empty()) {
    return markdown;
  }
  markdown += "\n# Project conventions\n\n";
  const Expected<std::string> rules = ReadTextFile(conventions_file);
  if (!rules) {
    markdown += std::format("> The project's conventions could not be read: {}\n",
                            rules.error().ToString());
    return markdown;
  }
  markdown += *rules;
  if (!markdown.ends_with('\n')) {
    markdown += '\n';
  }
  return markdown;
}

}  // namespace dsb::services
