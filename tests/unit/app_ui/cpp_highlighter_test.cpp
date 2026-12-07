#include "panels/cpp_highlighter.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

using Lexeme = std::pair<std::string, TokenClass>;
using Lexemes = std::vector<Lexeme>;

constexpr TokenClass kKeyword = TokenClass::kKeyword;
constexpr TokenClass kType = TokenClass::kType;
constexpr TokenClass kString = TokenClass::kString;
constexpr TokenClass kNumber = TokenClass::kNumber;
constexpr TokenClass kComment = TokenClass::kComment;
constexpr TokenClass kPunctuation = TokenClass::kPunctuation;
constexpr TokenClass kPlain = TokenClass::kPlain;

using Highlighter = std::vector<Token> (*)(std::string_view);

// Every token of `source` as its text and class.
Lexemes All(std::string_view source, Highlighter highlight = HighlightCpp) {
  Lexemes lexemes;
  for (const Token& token : highlight(source)) {
    lexemes.emplace_back(std::string(source.substr(token.begin, token.length)), token.kind);
  }
  return lexemes;
}

// The coloured tokens only: plain identifiers and whitespace are left out.
Lexemes Coloured(std::string_view source, Highlighter highlight = HighlightCpp) {
  Lexemes lexemes = All(source, highlight);
  std::erase_if(lexemes, [](const Lexeme& lexeme) { return lexeme.second == kPlain; });
  return lexemes;
}

TEST(HighlightCpp, ColoursAGeneratedSnippet) {
  EXPECT_EQ(Coloured(R"(StatusBadge("##id", {.text = "Hi", .tone = Tone::Warning});)"),
            (Lexemes{{"StatusBadge", kType},
                     {"(", kPunctuation},
                     {R"("##id")", kString},
                     {",", kPunctuation},
                     {"{.", kPunctuation},
                     {"=", kPunctuation},
                     {R"("Hi")", kString},
                     {",", kPunctuation},
                     {".", kPunctuation},
                     {"=", kPunctuation},
                     {"Tone", kType},
                     {"::", kPunctuation},
                     {"Warning", kType},
                     {"});", kPunctuation}}));
}

// What is wrong with `tokens` as a cover of `source`: a gap, an overlap, an empty token, two
// neighbours of one class, or an end short of the source's. Empty when nothing is.
std::string CoverProblem(std::string_view source, const std::vector<Token>& tokens) {
  std::size_t next = 0;
  for (std::size_t index = 0; index < tokens.size(); ++index) {
    const Token& token = tokens[index];
    if (token.begin != next || token.length == 0) {
      return "token " + std::to_string(index) + " does not start where the last one ended";
    }
    if (index > 0 && tokens[index - 1].kind == token.kind) {
      return "token " + std::to_string(index) + " is not merged into the one before";
    }
    next = token.begin + token.length;
  }
  return next == source.size() ? std::string() : std::string("the tokens end early");
}

TEST(HighlightCpp, CoversTheSourceExactly) {
  const std::string_view source =
      "static const int kMax = 0x1F; // limit\n/* a\nb */ f(\"x\\\"y\");";
  EXPECT_EQ(CoverProblem(source, HighlightCpp(source)), "");
  const std::string_view json = "{\n  \"a\": [1, \"b\"],\n  \"c\": null\n}\n";
  EXPECT_EQ(CoverProblem(json, HighlightJson(json)), "");
  EXPECT_TRUE(HighlightCpp("").empty());
}

TEST(HighlightCpp, TellsKeywordsFromTypesAndNames) {
  EXPECT_EQ(Coloured("static constexpr bool value = true; std::string_view name; auto x;"),
            (Lexemes{{"static", kKeyword},
                     {"constexpr", kKeyword},
                     {"bool", kType},
                     {"=", kPunctuation},
                     {"true", kKeyword},
                     {";", kPunctuation},
                     {"::", kPunctuation},
                     {"string_view", kType},
                     {";", kPunctuation},
                     {"auto", kKeyword},
                     {";", kPunctuation}}));
  // Words that merely contain a keyword or a type name, or lie inside one, are names.
  EXPECT_EQ(Coloured("constant returned cast int8 tic"), Lexemes{});
}

TEST(HighlightCpp, LexesNumbersWithTheirSuffixesAndSeparators) {
  EXPECT_EQ(Coloured("42 0.42F 1'000 0x1F 1e-5 .5 0x1p+3 7u"), (Lexemes{{"42", kNumber},
                                                                        {"0.42F", kNumber},
                                                                        {"1'000", kNumber},
                                                                        {"0x1F", kNumber},
                                                                        {"1e-5", kNumber},
                                                                        {".5", kNumber},
                                                                        {"0x1p+3", kNumber},
                                                                        {"7u", kNumber}}));
  // A minus that is not part of an exponent is an operator.
  EXPECT_EQ(Coloured("2-1"), (Lexemes{{"2", kNumber}, {"-", kPunctuation}, {"1", kNumber}}));
  // Digits inside a name do not start a number.
  EXPECT_EQ(Coloured("int32_t v2"), (Lexemes{{"int32_t", kType}}));
}

TEST(HighlightCpp, LexesStringAndCharacterLiterals) {
  EXPECT_EQ(Coloured(R"("a \"quoted\" word" 'x' '\'' u8"utf" L'w')"),
            (Lexemes{{R"("a \"quoted\" word")", kString},
                     {"'x'", kString},
                     {R"('\'')", kString},
                     {R"(u8"utf")", kString},
                     {"L'w'", kString}}));
  EXPECT_EQ(Coloured(R"--(R"x(a ")" b)x" 1)--"),
            (Lexemes{{R"--(R"x(a ")" b)x")--", kString}, {"1", kNumber}}));
  // Non-ASCII text stays inside its literal.
  EXPECT_EQ(Coloured("\"caf\xC3\xA9\";"),
            (Lexemes{{"\"caf\xC3\xA9\"", kString}, {";", kPunctuation}}));
}

TEST(HighlightCpp, EndsAnUnterminatedStringAtTheLineEnd) {
  EXPECT_EQ(Coloured("\"open\nnext;"), (Lexemes{{"\"open", kString}, {";", kPunctuation}}));
  // At the end of the text a string ends with it, as a raw string never closed does.
  EXPECT_EQ(Coloured("x = \"open"), (Lexemes{{"=", kPunctuation}, {"\"open", kString}}));
  EXPECT_EQ(Coloured("R\"x(open\nstill)"), (Lexemes{{"R\"x(open\nstill)", kString}}));
  // A delimiter no raw string may have, with a space, leaves an ordinary string.
  EXPECT_EQ(Coloured("R\"a b(x)a b\";"),
            (Lexemes{{"R\"a b(x)a b\"", kString}, {";", kPunctuation}}));
}

TEST(HighlightCpp, LexesLineAndBlockComments) {
  EXPECT_EQ(Coloured("a; // note \"x\"\n/* one\ntwo */ b /* open"),
            (Lexemes{{";", kPunctuation},
                     {"// note \"x\"", kComment},
                     {"/* one\ntwo */", kComment},
                     {"/* open", kComment}}));
  // A slash alone divides.
  EXPECT_EQ(Coloured("a / b"), (Lexemes{{"/", kPunctuation}}));
}

TEST(HighlightCpp, LexesPreprocessorDirectives) {
  EXPECT_EQ(Coloured("#include <dsb/dsb.h>\n  #define N 1\nint a = b # c;"),
            (Lexemes{{"#include", kKeyword},
                     {"<dsb/dsb.h>", kString},
                     {"#define", kKeyword},
                     {"N", kType},
                     {"1", kNumber},
                     {"int", kType},
                     {"=", kPunctuation},
                     {"#", kPunctuation},
                     {";", kPunctuation}}));
}

TEST(HighlightJson, LeavesObjectKeysPlain) {
  const std::string_view json = "{\n  \"text\": \"Hi\",\n  \"count\" : 3,\n  \"on\": true\n}\n";
  EXPECT_EQ(Coloured(json, HighlightJson), (Lexemes{{"{", kPunctuation},
                                                    {":", kPunctuation},
                                                    {"\"Hi\"", kString},
                                                    {",", kPunctuation},
                                                    {":", kPunctuation},
                                                    {"3", kNumber},
                                                    {",", kPunctuation},
                                                    {":", kPunctuation},
                                                    {"true", kKeyword},
                                                    {"}", kPunctuation}}));
  // A key joins the whitespace before it in one plain token.
  EXPECT_EQ(All("{\"a\": 1}", HighlightJson), (Lexemes{{"{", kPunctuation},
                                                       {"\"a\"", kPlain},
                                                       {":", kPunctuation},
                                                       {" ", kPlain},
                                                       {"1", kNumber},
                                                       {"}", kPunctuation}}));
  EXPECT_EQ(All("[\"x\"]", HighlightJson),
            (Lexemes{{"[", kPunctuation}, {"\"x\"", kString}, {"]", kPunctuation}}));
}

TEST(HighlightCpp, KeepsWhitespaceAndNamesPlain) {
  EXPECT_EQ(All("a  b\n"), (Lexemes{{"a  b\n", kPlain}}));
}

}  // namespace
}  // namespace dsb::app_ui
