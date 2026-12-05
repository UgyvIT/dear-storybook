#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace dsb::app_ui {

/// What a stretch of C++ source is, as far as colouring goes.
enum class TokenClass {
  kPlain,        ///< Identifiers, whitespace, anything without a colour of its own.
  kKeyword,      ///< Language keywords and preprocessor directives ("const", "#include").
  kType,         ///< Built-in and standard type names, and capitalised identifiers.
  kString,       ///< String and character literals, raw strings and include paths.
  kNumber,       ///< Integer and floating-point literals with their suffixes.
  kComment,      ///< Line and block comments.
  kPunctuation,  ///< Operators, brackets, separators.
};

/// The bytes [begin, begin + length) of the source, all of one class.
struct Token {
  std::size_t begin = 0;
  std::size_t length = 0;
  TokenClass kind = TokenClass::kPlain;

  bool operator==(const Token&) const = default;
};

/// Splits C++ source into coloured tokens for the Code panel. The tokens cover `source`
/// exactly, in order and without gaps, and neighbours of the same class are merged, so a
/// caller draws each token as one run of text. This is a lexer for display, not a parser: it
/// knows literals, comments, keywords and a few type names, and calls every capitalised
/// identifier a type, which is right for the generated snippets (StatusBadge, Tone::Warning).
/// Unterminated strings end at the line's end and unterminated comments at the source's end,
/// so a half-typed snippet still colours sensibly.
[[nodiscard]] std::vector<Token> HighlightCpp(std::string_view source);

/// HighlightCpp for JSON: the same literals and punctuation (true and false come out as
/// keywords, null as a name), except that object keys, the strings followed by ':', stay
/// plain, so the names read apart from the string values. The tokens cover `json` as
/// HighlightCpp's do.
[[nodiscard]] std::vector<Token> HighlightJson(std::string_view json);

}  // namespace dsb::app_ui
