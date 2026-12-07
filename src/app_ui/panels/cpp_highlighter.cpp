#include "panels/cpp_highlighter.h"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

#include "panels/cpp_lexemes.h"

namespace dsb::app_ui {
namespace {

using cpp_lexemes::ClassOfIdentifier;
using cpp_lexemes::IsDigit;
using cpp_lexemes::IsIdentifierChar;
using cpp_lexemes::IsIdentifierStart;
using cpp_lexemes::IsRawPrefix;
using cpp_lexemes::IsSpace;
using cpp_lexemes::IsStringPrefix;
using cpp_lexemes::LineEnd;
using cpp_lexemes::NumberEnd;
using cpp_lexemes::QuotedEnd;
using cpp_lexemes::RawEnd;

// Adds `token` to `tokens`, merged into the last one when both are of one class and touch.
void Append(std::vector<Token>& tokens, const Token& token) {
  if (!tokens.empty() && tokens.back().kind == token.kind
      && tokens.back().begin + tokens.back().length == token.begin) {
    tokens.back().length += token.length;
  } else {
    tokens.push_back(token);
  }
}

// Whether a ':' follows `end`, past any whitespace: the string before it is an object key.
bool KeyEndsAt(std::string_view json, std::size_t end) {
  const std::size_t next = json.find_first_not_of(" \t\r\n", end);
  return next != std::string_view::npos && json[next] == ':';
}

// Walks the source once, picking the scanner for what starts at each position and emitting
// what it covers as one token.
class Lexer {
 public:
  explicit Lexer(std::string_view source) : source_(source) {}

  std::vector<Token> Run() {
    while (pos_ < source_.size()) {
      Step();
    }
    return std::move(tokens_);
  }

 private:
  [[nodiscard]] char At(std::size_t index) const noexcept {
    return index < source_.size() ? source_[index] : '\0';
  }

  [[nodiscard]] bool LooksAt(std::string_view text) const noexcept {
    return source_.substr(pos_).starts_with(text);
  }

  // Emits [pos_, end) as one token and moves past it.
  void Emit(std::size_t end, TokenClass kind) {
    const std::size_t length = std::min(end, source_.size()) - pos_;
    Append(tokens_, {.begin = pos_, .length = length, .kind = kind});
    pos_ += length;
  }

  void Step() {
    const char c = source_[pos_];
    if (IsSpace(c)) {
      line_start_ = line_start_ || c == '\n';
      Emit(pos_ + 1, TokenClass::kPlain);
      return;
    }
    const bool at_line_start = std::exchange(line_start_, false);
    if (LooksAt("//")) {
      Emit(LineEnd(source_, pos_), TokenClass::kComment);
    } else if (LooksAt("/*")) {
      const std::size_t close = source_.find("*/", pos_ + 2);
      Emit(close == std::string_view::npos ? source_.size() : close + 2, TokenClass::kComment);
    } else if (c == '#' && at_line_start) {
      Directive();
    } else if (c == '"' || c == '\'') {
      Emit(QuotedEnd(source_, pos_), TokenClass::kString);
    } else if (IsDigit(c) || (c == '.' && IsDigit(At(pos_ + 1)))) {
      Emit(NumberEnd(source_, pos_), TokenClass::kNumber);
    } else if (IsIdentifierStart(c)) {
      Identifier();
    } else {
      Emit(pos_ + 1, TokenClass::kPunctuation);
    }
  }

  // A name, or the prefix of the string literal that follows it (u8"text", R"(raw)").
  void Identifier() {
    std::size_t end = pos_ + 1;
    while (end < source_.size() && IsIdentifierChar(source_[end])) {
      ++end;
    }
    const std::string_view word = source_.substr(pos_, end - pos_);
    const char next = At(end);
    if (next == '"' && IsRawPrefix(word)) {
      Emit(RawEnd(source_, end), TokenClass::kString);
    } else if ((next == '"' || next == '\'') && IsStringPrefix(word)) {
      Emit(QuotedEnd(source_, end), TokenClass::kString);
    } else {
      Emit(end, ClassOfIdentifier(word));
    }
  }

  // "#include", "# define": the directive is a keyword; an include's <path> is a string.
  void Directive() {
    std::size_t end = pos_ + 1;
    while (At(end) == ' ' || At(end) == '\t') {
      ++end;
    }
    const std::size_t name = end;
    while (end < source_.size() && IsIdentifierChar(source_[end])) {
      ++end;
    }
    const bool include = source_.substr(name, end - name) == "include";
    Emit(end, TokenClass::kKeyword);
    if (!include) {
      return;
    }
    while (At(pos_) == ' ' || At(pos_) == '\t') {
      Emit(pos_ + 1, TokenClass::kPlain);
    }
    if (At(pos_) == '<') {
      const std::size_t close = source_.find('>', pos_);
      const std::size_t line_end = LineEnd(source_, pos_);
      Emit(close < line_end ? close + 1 : line_end, TokenClass::kString);
    }
  }

  std::string_view source_;
  std::size_t pos_ = 0;
  bool line_start_ = true;
  std::vector<Token> tokens_;
};

}  // namespace

std::vector<Token> HighlightCpp(std::string_view source) {
  return Lexer(source).Run();
}

std::vector<Token> HighlightJson(std::string_view json) {
  std::vector<Token> tokens;
  for (Token token : HighlightCpp(json)) {
    if (token.kind == TokenClass::kString && KeyEndsAt(json, token.begin + token.length)) {
      token.kind = TokenClass::kPlain;
    }
    Append(tokens, token);
  }
  return tokens;
}

}  // namespace dsb::app_ui
