#include "markdown.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace dsb::services::markdown {
namespace {

std::size_t LongestBacktickRun(std::string_view text) {
  std::size_t longest = 0;
  std::size_t run = 0;
  for (const char c : text) {
    run = c == '`' ? run + 1 : 0;
    longest = std::max(longest, run);
  }
  return longest;
}

}  // namespace

std::string Code(std::string_view text) {
  if (text.empty()) {
    return {};
  }
  const std::string fence(LongestBacktickRun(text) + 1, '`');
  // A space keeps a leading or trailing backtick apart from the fence; Markdown strips it.
  const bool pad = text.front() == '`' || text.back() == '`';
  const std::string_view space = pad ? " " : "";
  return fence + std::string(space) + std::string(text) + std::string(space) + fence;
}

std::string CodeBlock(std::string_view language, std::string_view code) {
  const std::string fence(std::max<std::size_t>(3, LongestBacktickRun(code) + 1), '`');
  std::string block = fence + std::string(language) + '\n' + std::string(code);
  if (!block.ends_with('\n')) {
    block += '\n';
  }
  return block + fence + '\n';
}

std::string Cell(std::string_view text) {
  std::string cell;
  cell.reserve(text.size());
  for (const char c : text) {
    if (c == '|') {
      cell += "\\|";
    } else if (c == '\n') {
      cell += ' ';
    } else if (c != '\r') {
      cell += c;
    }
  }
  return cell;
}

}  // namespace dsb::services::markdown
