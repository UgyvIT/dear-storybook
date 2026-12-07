// ParseDiagnostics: the compiler, linker and CMake messages in a build's output.

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/services/build_runner.h"

namespace dsb::services {
namespace {

// libstdc++'s std::regex recurses about once per character it reads, so a line of some
// kilobytes, as template errors print, overflowed the stack. The patterns read only a line's
// head, which holds all that a diagnostic says before its message; the message is then taken
// from the whole line.
constexpr std::size_t kHeadBytes = 1024;

// GCC and Clang: file:line:col: severity: message, the column optional.
const std::regex& GccPattern() {
  static const std::regex kPattern(
      R"(^(.+?):(\d+):(?:(\d+):)? (fatal error|error|warning|note): (.*)$)");
  return kPattern;
}

// MSVC: file(line,col): severity C1234: message, the column and the code optional.
const std::regex& MsvcPattern() {
  static const std::regex kPattern(
      R"(^(.+?)\((\d+)(?:,(\d+))?\) ?: (fatal error|error|warning|note)(?: ([A-Z]+\d+))?: (.*)$)");
  return kPattern;
}

// MSVC's linker: main.obj : error LNK2019: message.
const std::regex& MsvcLinkerPattern() {
  static const std::regex kPattern(R"(^(.+?) : (fatal error|error|warning) ([A-Z]+\d+): (.*)$)");
  return kPattern;
}

// GNU ld: file:line: or file:(.section+0x1a): before "undefined reference to".
const std::regex& UndefinedReferencePattern() {
  static const std::regex kPattern(
      R"(([^\s:][^:]*):(?:(\d+)|\([^)]*\)): (undefined reference to .*)$)");
  return kPattern;
}

// A tool's own complaint: collect2: error: ..., ld.lld: error: ..., clang++: error: ...
const std::regex& ToolPattern() {
  static const std::regex kPattern(R"(^([\w.+-]+): (fatal error|error): (.*)$)");
  return kPattern;
}

// CMake Error at CMakeLists.txt:12 (add_library):
const std::regex& CMakePattern() {
  static const std::regex kPattern(
      R"(^CMake (Error|Warning)(?: \(dev\))? at (.+?):(\d+) \((\w+)\):$)");
  return kPattern;
}

std::string_view WithoutTrailing(std::string_view text, char character) {
  while (!text.empty() && text.back() == character) {
    text.remove_suffix(1);
  }
  return text;
}

std::string Severity(std::string_view word) {
  if (word == "fatal error" || word == "Error") {
    return "error";
  }
  return word == "Warning" ? "warning" : std::string(word);
}

int Number(const std::ssub_match& match) {
  int value = 0;
  if (match.matched) {
    std::from_chars(&*match.first, &*match.first + match.length(), value);
  }
  return value;
}

// Where the escape sequence at `start` (an ESC) ends, at its last byte: a colour such as
// "\x1b[1;31m" at its final byte, or a link GCC puts around an option's name with
// -fdiagnostics-urls=always, "\x1b]8;;URL\x1b\\", at BEL or ESC backslash. Past the end of
// `line` when it is cut short; npos for any other ESC.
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
  return std::string_view::npos;
}

// `line` without its colours and links.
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

bool MayHoldDiagnostic(std::string_view line) {
  return line.find("error") != std::string_view::npos
         || line.find("warning") != std::string_view::npos
         || line.find("note") != std::string_view::npos
         || line.find("undefined reference") != std::string_view::npos
         || line.starts_with("Undefined symbols") || line.starts_with("CMake ");
}

// The rest of `line` from where group `group` of `m`, a match in the line's head, starts: a
// message runs to the end of the line, past the head.
std::string From(const std::string& line, const std::smatch& m, std::size_t group) {
  return line.substr(static_cast<std::size_t>(m.position(group)));
}

// The diagnostic `line` holds, reading `next` for what CMake writes below its first line.
std::optional<Diagnostic> ParseLine(const std::string& line, std::string_view next) {
  const std::string head = line.substr(0, kHeadBytes);
  std::smatch m;
  if (std::regex_match(head, m, GccPattern())) {
    return Diagnostic{m[1].str(), Number(m[2]), Number(m[3]), Severity(m[4].str()),
                      From(line, m, 5)};
  }
  if (std::regex_match(head, m, MsvcPattern())) {
    std::string message = m[5].matched ? m[5].str() + ": " + From(line, m, 6) : From(line, m, 6);
    return Diagnostic{m[1].str(), Number(m[2]), Number(m[3]), Severity(m[4].str()),
                      std::move(message)};
  }
  if (std::regex_match(head, m, MsvcLinkerPattern())) {
    return Diagnostic{m[1].str(), 0, 0, Severity(m[2].str()), m[3].str() + ": " + From(line, m, 4)};
  }
  if (std::regex_search(head, m, UndefinedReferencePattern())) {
    return Diagnostic{m[1].str(), Number(m[2]), 0, "error", From(line, m, 3)};
  }
  if (const std::size_t at = line.find("undefined reference to"); at != std::string::npos) {
    return Diagnostic{{}, 0, 0, "error", line.substr(at)};
  }
  if (line.starts_with("Undefined symbols for architecture")) {
    return Diagnostic{{}, 0, 0, "error", std::string(WithoutTrailing(line, ':'))};
  }
  if (line.size() <= kHeadBytes && std::regex_match(line, m, CMakePattern())) {
    const std::string_view detail = Trim(next);
    return Diagnostic{m[2].str(), Number(m[3]), 0, Severity(m[1].str()),
                      detail.empty() ? m[4].str() + " failed" : std::string(detail)};
  }
  if (std::regex_match(head, m, ToolPattern())) {
    return Diagnostic{{}, 0, 0, "error", m[1].str() + ": " + From(line, m, 3)};
  }
  return std::nullopt;
}

int Rank(const Diagnostic& diagnostic) {
  if (diagnostic.severity == "error") {
    return 0;
  }
  return diagnostic.severity == "note" ? 2 : 1;
}

// The first kMaxDiagnostics by severity, back in output order.
std::vector<Diagnostic> Limited(std::vector<Diagnostic> all) {
  if (all.size() <= kMaxDiagnostics) {
    return all;
  }
  std::vector<std::size_t> order(all.size());
  for (std::size_t i = 0; i < order.size(); ++i) {
    order[i] = i;
  }
  std::ranges::stable_sort(order, {}, [&all](std::size_t i) { return Rank(all[i]); });
  order.resize(kMaxDiagnostics);
  std::ranges::sort(order);
  std::vector<Diagnostic> kept;
  kept.reserve(order.size());
  for (const std::size_t i : order) {
    kept.push_back(std::move(all[i]));
  }
  return kept;
}

}  // namespace

std::vector<Diagnostic> ParseDiagnostics(std::string_view output) {
  std::vector<std::string> lines;
  for (const std::string_view raw : Split(output, '\n')) {
    lines.push_back(WithoutEscapes(WithoutTrailing(raw, '\r')));
  }
  std::vector<Diagnostic> found;
  std::set<std::tuple<std::string, int, int, std::string, std::string>> seen;
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (!MayHoldDiagnostic(lines[i])) {
      continue;
    }
    const std::string_view next = i + 1 < lines.size() ? lines[i + 1] : std::string_view();
    std::optional<Diagnostic> diagnostic = ParseLine(lines[i], next);
    if (!diagnostic) {
      continue;
    }
    if (seen.emplace(diagnostic->file, diagnostic->line, diagnostic->column, diagnostic->severity,
                     diagnostic->message)
            .second) {
      found.push_back(std::move(*diagnostic));
    }
  }
  return Limited(std::move(found));
}

}  // namespace dsb::services
