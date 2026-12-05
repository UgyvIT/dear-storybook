#pragma once

// The scanners behind HighlightCpp: what a character can start, how a word is coloured, and
// where each kind of lexeme ends. Each takes the whole source and a position in it, so the
// lexer only decides which scanner applies.

#include <cstddef>
#include <string_view>

#include "panels/cpp_highlighter.h"

namespace dsb::app_ui::cpp_lexemes {

[[nodiscard]] bool IsDigit(char c) noexcept;
[[nodiscard]] bool IsSpace(char c) noexcept;
/// Letters, '_' and the bytes of UTF-8 sequences, so a multibyte character is never split
/// into punctuation.
[[nodiscard]] bool IsIdentifierStart(char c) noexcept;
[[nodiscard]] bool IsIdentifierChar(char c) noexcept;

/// A keyword, a known or capitalised type name, or a plain name.
[[nodiscard]] TokenClass ClassOfIdentifier(std::string_view word);
/// "u8", "u", "U", "L": the word before a quote that belongs to the literal.
[[nodiscard]] bool IsStringPrefix(std::string_view word);
/// "R", "u8R", "uR", "UR", "LR": the same for raw strings.
[[nodiscard]] bool IsRawPrefix(std::string_view word);

/// The position of the line end at or after `from`, or the source's end.
[[nodiscard]] std::size_t LineEnd(std::string_view source, std::size_t from) noexcept;
/// The end of the literal whose opening quote is at `open`: past the closing quote, or the
/// line's end when it has none. A backslash escapes the next character.
[[nodiscard]] std::size_t QuotedEnd(std::string_view source, std::size_t open) noexcept;
/// The end of R"delim(...)delim" with its opening quote at `open`; the source's end when it
/// is not closed. A malformed delimiter makes it an ordinary string (QuotedEnd).
[[nodiscard]] std::size_t RawEnd(std::string_view source, std::size_t open);
/// The end of the number starting at `start`: digits, letters (hex digits, suffixes), '.',
/// digit separators and a sign after an exponent, as in 42, 0.42F, 1'000, 0x1F, 1e-5, 0x1p+3.
[[nodiscard]] std::size_t NumberEnd(std::string_view source, std::size_t start) noexcept;

}  // namespace dsb::app_ui::cpp_lexemes
