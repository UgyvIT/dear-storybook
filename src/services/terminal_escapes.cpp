#include "terminal_escapes.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace dsb::services {
namespace {

// Where the escape sequence at `start` (an ESC) ends, at its last byte: a colour at its final
// byte, a link at BEL or ESC backslash, any other escape at the byte after its intermediates,
// such as the B of ESC ( B. Past the end of `line` when it is cut short; npos for an ESC that
// starts no escape.
std::size_t EscapeEnd(std::string_view line, std::size_t start) {
  if (start + 1 >= line.size()) {
    return std::string_view::npos;
  }
  std::size_t i = start + 2;
  if (line[start + 1] == '[') {
    while (i < line.size() && (line[i] < '@' || line[i] > '~')) {
      ++i;
    }
    return i;
  }
  if (line[start + 1] == ']') {
    while (i < line.size() && line[i] != '\x07' && !line.substr(i).starts_with("\x1b\\")) {
      ++i;
    }
    return i < line.size() && line[i] == '\x1b' ? i + 1 : i;
  }
  i = start + 1;
  while (i < line.size() && line[i] >= ' ' && line[i] <= '/') {  // intermediate bytes
    ++i;
  }
  const bool ends = i < line.size() && line[i] >= '0' && line[i] <= '~';
  return ends || (i == line.size() && i > start + 1) ? i : std::string_view::npos;
}

}  // namespace

std::string WithoutEscapes(std::string_view line) {
  std::string plain;
  plain.reserve(line.size());
  for (std::size_t i = 0; i < line.size(); ++i) {
    if (line[i] == '\x1b') {
      if (const std::size_t end = EscapeEnd(line, i); end != std::string_view::npos) {
        i = end;
        continue;
      }
    }
    plain += line[i];
  }
  return plain;
}

}  // namespace dsb::services
