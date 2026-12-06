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

bool HasIdentifier(std::string_view content, std::string_view identifier) {
  const auto is_identifier_char = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
  };
  for (std::size_t at = content.find(identifier); at != std::string_view::npos;
       at = content.find(identifier, at + 1)) {
    const std::size_t end = at + identifier.size();
    if ((at == 0 || !is_identifier_char(content[at - 1]))
        && (end == content.size() || !is_identifier_char(content[end]))) {
      return true;
    }
  }
  return false;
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
