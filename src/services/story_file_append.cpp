#include "story_file_append.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

#include "dsb/base/strings.h"
#include "dsb/describe/saved_story_code.h"

namespace dsb::services {

bool HasSavedStory(std::string_view content, std::string_view story_id) {
  const std::string marker = describe::SavedStoryMarker(story_id);
  // Trim also drops the '\r' of CRLF line ends.
  return std::ranges::any_of(Split(content, '\n'),
                             [&marker](std::string_view line) { return Trim(line) == marker; });
}

std::string AppendBlock(std::string_view content, std::string_view block) {
  const std::size_t first_line_end = content.find('\n');
  const bool crlf = first_line_end != std::string_view::npos && first_line_end > 0
                    && content[first_line_end - 1] == '\r';
  const std::string_view newline = crlf ? "\r\n" : "\n";
  std::string appended(content);
  if (!appended.empty()) {
    if (!appended.ends_with('\n')) {
      appended += newline;
    }
    appended += newline;
  }
  appended += crlf ? ReplaceAll(block, "\n", "\r\n") : std::string(block);
  return appended;
}

}  // namespace dsb::services
