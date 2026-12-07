// The well-formedness checker the report tests rely on must itself catch broken markup.

#include "markup_checker.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb::testing {
namespace {

TEST(MarkupCheckerTest, AcceptsWellFormedXml) {
  EXPECT_TRUE(IsWellFormed(R"(<?xml version="1.0" encoding="UTF-8"?>
<a x="1" y='&amp;&#10;&#x26;'><!-- note --><b/>text &lt; &quot;ő&quot;<c></c></a>
)",
                           MarkupDialect::kXml));
}

TEST(MarkupCheckerTest, RejectsBrokenXml) {
  for (const std::string_view broken : {
           "",                        // no root
           "<a>",                     // never closed
           "<a></b>",                 // wrong end tag
           "<a><b></a></b>",          // crossed
           "<a/><b/>",                // two roots
           "text<a/>",                // text outside the root
           "<a x=1/>",                // unquoted attribute
           "<a x='1' x='2'/>",        // repeated attribute
           "<a x='<'/>",              // raw '<' in a value
           "<a x='1/>",               // unterminated value
           "<a>&</a>",                // raw '&'
           "<a>&nbsp;</a>",           // not an XML entity
           "<a>&#xZZ;</a>",           // bad character reference
           "<a>1 < 2</a>",            // raw '<'
           "<a>\x01</a>",             // forbidden control character
           "<a>\xFF</a>",             // malformed UTF-8
           "<a><!-- open </a>",       // unterminated comment
           "<a>&#1;</a>",             // a reference to a forbidden character
           "<a>&#xD800;</a>",         // to a surrogate
           "<a>&#xFFFE;</a>",         // to a noncharacter
           "<a>&#x110000;</a>",       // beyond Unicode
           "<a>&#99999999999;</a>",   // beyond 32 bits
           "<a x='1'y='2'/>",         // no space between attributes
           "<a><!-- a -- b --></a>",  // '--' in a comment
           "<a><!-- a ---></a>",      // a comment ending in '-'
           "<a><!-- \x01 --></a>",    // a forbidden character in a comment
       }) {
    EXPECT_FALSE(IsWellFormed(broken, MarkupDialect::kXml)) << broken;
  }
}

TEST(MarkupCheckerTest, AcceptsTheHtmlDialect) {
  EXPECT_TRUE(IsWellFormed(R"(<!DOCTYPE html>
<html><head><meta charset="utf-8"><style>a < b { }</style></head>
<body><img src="a.png" alt=""><br><input type="radio" checked="">
<script>if (a < b && c) { x = "</div>"; }</script></body></html>
)",
                           MarkupDialect::kHtml));
}

TEST(MarkupCheckerTest, RejectsBrokenHtml) {
  EXPECT_FALSE(IsWellFormed("<html></html>", MarkupDialect::kHtml));  // no doctype
  EXPECT_FALSE(IsWellFormed("<!DOCTYPE html><html><div></html>", MarkupDialect::kHtml));
  EXPECT_FALSE(IsWellFormed("<!DOCTYPE html><html><script>x</html>", MarkupDialect::kHtml));
  EXPECT_FALSE(IsWellFormed("<a><img></a>", MarkupDialect::kXml));  // void only in HTML
}

TEST(MarkupCheckerTest, NamesWhereTheProblemIs) {
  const ::testing::AssertionResult result =
      IsWellFormed("<a>\n  <b>&</b>\n</a>", MarkupDialect::kXml);
  EXPECT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("line 2, column 6"), std::string::npos)
      << result.message();
}

}  // namespace
}  // namespace dsb::testing
