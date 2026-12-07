#include "xml_escape.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb::snapshot {
namespace {

constexpr std::string_view kReplacement = "\xEF\xBF\xBD";  // U+FFFD in UTF-8

TEST(XmlEscapeTest, EscapesMarkupCharacters) {
  EXPECT_EQ(EscapeXmlText(R"(<a href="x">Tom & 'Jerry'</a>)"),
            "&lt;a href=&quot;x&quot;&gt;Tom &amp; &#39;Jerry&#39;&lt;/a&gt;");
  EXPECT_EQ(EscapeXmlAttribute("a<b>&\"'"), "a&lt;b&gt;&amp;&quot;&#39;");
}

TEST(XmlEscapeTest, EscapesReferencesAgain) {
  EXPECT_EQ(EscapeXmlText("&amp; &#38;"), "&amp;amp; &amp;#38;");
}

TEST(XmlEscapeTest, KeepsPlainAndNonAsciiText) {
  EXPECT_EQ(EscapeXmlText(""), "");
  EXPECT_EQ(EscapeXmlText("Kijelzők/Állapotcímke ✓ 😀"), "Kijelzők/Állapotcímke ✓ 😀");
  EXPECT_EQ(EscapeXmlAttribute("dark-normal-100"), "dark-normal-100");
}

TEST(XmlEscapeTest, KeepsLineBreaksInTextButNotInAttributes) {
  EXPECT_EQ(EscapeXmlText("a\tb\nc"), "a\tb\nc");
  EXPECT_EQ(EscapeXmlAttribute("a\tb\nc"), "a&#9;b&#10;c");
}

TEST(XmlEscapeTest, PreservesCarriageReturnsAsReferences) {
  EXPECT_EQ(EscapeXmlText("a\r\nb"), "a&#13;\nb");
  EXPECT_EQ(EscapeXmlAttribute("a\rb"), "a&#13;b");
}

TEST(XmlEscapeTest, ReplacesControlCharactersXmlForbids) {
  const std::string controls{'a', '\0', '\x01', '\x1B', '\x1F', 'b'};
  EXPECT_EQ(EscapeXmlText(controls), "a" + std::string(kReplacement) + std::string(kReplacement)
                                         + std::string(kReplacement) + std::string(kReplacement)
                                         + "b");
  EXPECT_EQ(EscapeXmlText("\x7F"), "\x7F");  // DEL is allowed in XML 1.0
}

TEST(XmlEscapeTest, ReplacesMalformedUtf8AndNonCharacters) {
  EXPECT_EQ(EscapeXmlText("a\xFF"
                          "b"),
            "a" + std::string(kReplacement) + "b");
  EXPECT_EQ(EscapeXmlText("\xC3"), kReplacement);  // truncated sequence
  EXPECT_EQ(EscapeXmlText("\xED\xA0\x80"), std::string(kReplacement) + std::string(kReplacement)
                                               + std::string(kReplacement));  // a surrogate
  EXPECT_EQ(EscapeXmlText("\xEF\xBF\xBE"), kReplacement);                     // U+FFFE
  EXPECT_EQ(EscapeXmlText("\xEF\xBF\xBF"), kReplacement);                     // U+FFFF
  EXPECT_EQ(EscapeXmlText("\xEF\xBF\xBD"), kReplacement);  // U+FFFD itself is fine
}

}  // namespace
}  // namespace dsb::snapshot
