#include "markup_checker.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/utf8.h"

namespace dsb::testing {
namespace {

constexpr std::array<std::string_view, 6> kVoidElements{"meta", "img", "input", "br", "hr", "link"};
constexpr std::array<std::string_view, 2> kRawTextElements{"script", "style"};
constexpr std::array<std::string_view, 5> kNamedReferences{"amp", "lt", "gt", "quot", "apos"};

bool Contains(std::span<const std::string_view> names, std::string_view name) {
  return std::ranges::find(names, name) != names.end();
}

bool IsNameStart(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == ':';
}

bool IsNameChar(char c) {
  return IsNameStart(c) || (c >= '0' && c <= '9') || c == '-' || c == '.';
}

bool IsSpace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool IsDigit(char c) {
  return c >= '0' && c <= '9';
}

bool IsHexDigit(char c) {
  return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

// "#38" or "#x26", the body of a character reference.
bool IsNumericReference(std::string_view body) {
  if (body.starts_with("#x")) {
    return body.size() > 2 && std::ranges::all_of(body.substr(2), IsHexDigit);
  }
  return body.size() > 1 && body.front() == '#' && std::ranges::all_of(body.substr(1), IsDigit);
}

bool IsAllowedCharacter(char32_t c) {
  return c >= 0x20 ? c != 0xFFFE && c != 0xFFFF : c == U'\t' || c == U'\n' || c == U'\r';
}

class MarkupChecker {
 public:
  MarkupChecker(std::string_view text, MarkupDialect dialect) : text_(text), dialect_(dialect) {}

  // The first problem, or nullopt for well-formed markup.
  std::optional<std::string> Check() {
    Prolog();
    while (!problem_ && pos_ < text_.size()) {
      Node();
    }
    if (!problem_ && !open_.empty()) {
      Fail(std::format("<{}> is never closed", open_.back()));
    }
    if (!problem_ && !seen_root_) {
      Fail("there is no root element");
    }
    return problem_;
  }

 private:
  [[nodiscard]] bool At(std::string_view token) const {
    return text_.substr(pos_).starts_with(token);
  }
  [[nodiscard]] bool Html() const { return dialect_ == MarkupDialect::kHtml; }

  void Fail(const std::string& message) {
    if (problem_) {
      return;
    }
    const std::string_view before = text_.substr(0, pos_);
    const auto line = std::ranges::count(before, '\n') + 1;
    const std::size_t line_start = before.rfind('\n');
    const std::size_t column = line_start == std::string_view::npos ? pos_ + 1 : pos_ - line_start;
    problem_ = std::format("line {}, column {}: {}", line, column, message);
  }

  void Prolog() {
    if (At("<?xml")) {
      Skip("?>", "an unterminated XML declaration");
    }
    SkipSpace();
    constexpr std::string_view kDoctype = "<!DOCTYPE html>";
    if (Html() && !At(kDoctype)) {
      Fail("missing <!DOCTYPE html>");
    } else if (Html()) {
      pos_ += kDoctype.size();
    }
  }

  // Moves past the next `end`.
  void Skip(std::string_view end, std::string_view what) {
    const std::size_t found = text_.find(end, pos_);
    if (found == std::string_view::npos) {
      Fail(std::string(what));
      pos_ = text_.size();
      return;
    }
    pos_ = found + end.size();
  }

  void SkipSpace() {
    while (pos_ < text_.size() && IsSpace(text_[pos_])) {
      ++pos_;
    }
  }

  void Node() {
    if (At("<!--")) {
      Skip("-->", "an unterminated comment");
    } else if (At("</")) {
      EndTag();
    } else if (At("<")) {
      StartTag();
    } else {
      Text();
    }
  }

  std::string Name() {
    const std::size_t start = pos_;
    if (pos_ >= text_.size() || !IsNameStart(text_[pos_])) {
      Fail("a name was expected");
      return {};
    }
    while (pos_ < text_.size() && IsNameChar(text_[pos_])) {
      ++pos_;
    }
    return std::string(text_.substr(start, pos_ - start));
  }

  void StartTag() {
    ++pos_;  // '<'
    const std::string name = Name();
    if (open_.empty() && seen_root_) {
      Fail(std::format("<{}> is a second root element", name));
    }
    seen_root_ = true;
    Attributes();
    if (problem_) {
      return;
    }
    const bool self_closed = At("/>");
    pos_ += self_closed ? 2 : 1;
    if (self_closed || (Html() && Contains(kVoidElements, name))) {
      return;
    }
    if (Html() && Contains(kRawTextElements, name)) {
      Skip("</" + name + ">", std::format("<{}> is never closed", name));
      return;
    }
    open_.push_back(name);
  }

  void Attributes() {
    std::set<std::string> names;
    while (!problem_) {
      SkipSpace();
      if (At("/>") || At(">")) {
        return;
      }
      const std::string name = Name();
      if (!names.insert(name).second) {
        Fail(std::format("attribute {} is repeated", name));
      }
      if (!At("=\"") && !At("='")) {
        Fail(std::format("attribute {} needs a quoted value", name));
        return;
      }
      const char quote = text_[pos_ + 1];
      pos_ += 2;
      Characters(quote);
      if (pos_ >= text_.size()) {
        Fail("an unterminated attribute value");
        return;
      }
      ++pos_;  // the closing quote
    }
  }

  void EndTag() {
    pos_ += 2;
    const std::string name = Name();
    SkipSpace();
    if (!At(">")) {
      Fail(std::format("</{}> is not closed with '>'", name));
      return;
    }
    ++pos_;
    if (open_.empty() || open_.back() != name) {
      Fail(std::format("</{}> does not close the open element", name));
      return;
    }
    open_.pop_back();
  }

  void Text() {
    const std::size_t start = pos_;
    Characters('<');
    const std::string_view text = text_.substr(start, pos_ - start);
    if (open_.empty() && !std::ranges::all_of(text, IsSpace)) {
      Fail("text outside the root element");
    }
  }

  // Checks characters up to (not including) `stop`, or the end.
  void Characters(char stop) {
    while (!problem_ && pos_ < text_.size() && text_[pos_] != stop) {
      if (text_[pos_] == '<') {
        Fail("a raw '<'");
      } else if (text_[pos_] == '&') {
        Reference();
      } else {
        const utf8::DecodedCodePoint decoded = utf8::DecodeOne(text_.substr(pos_));
        if (!decoded.valid || !IsAllowedCharacter(decoded.code_point)) {
          Fail("malformed UTF-8 or a forbidden control character");
        }
        pos_ += decoded.length;
      }
    }
  }

  void Reference() {
    const std::size_t end = text_.find(';', pos_);
    const std::string_view body =
        end == std::string_view::npos ? std::string_view() : text_.substr(pos_ + 1, end - pos_ - 1);
    if (!IsNumericReference(body) && !Contains(kNamedReferences, body)) {
      Fail("a raw '&' or an unknown reference");
      return;
    }
    pos_ = end + 1;
  }

  std::string_view text_;
  MarkupDialect dialect_;
  std::size_t pos_ = 0;
  std::vector<std::string> open_;
  bool seen_root_ = false;
  std::optional<std::string> problem_;
};

}  // namespace

::testing::AssertionResult IsWellFormed(std::string_view text, MarkupDialect dialect) {
  MarkupChecker checker(text, dialect);
  if (std::optional<std::string> problem = checker.Check()) {
    return ::testing::AssertionFailure() << *problem;
  }
  return ::testing::AssertionSuccess();
}

}  // namespace dsb::testing
