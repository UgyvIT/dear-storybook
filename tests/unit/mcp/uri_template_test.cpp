#include <optional>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/mcp/resource.h"

namespace dsb::mcp {
namespace {

// The variables of a match, or {{"<no match>", ""}} when the URI does not match.
UriVariables Variables(std::string_view uri_template, std::string_view uri) {
  return MatchUriTemplate(uri_template, uri).value_or(UriVariables{{"<no match>", ""}});
}

bool Matches(std::string_view uri_template, std::string_view uri) {
  return MatchUriTemplate(uri_template, uri).has_value();
}

TEST(MatchUriTemplate, MatchesLiteralTemplatesExactly) {
  EXPECT_EQ(Variables("dsb://conventions", "dsb://conventions"), UriVariables{});
  EXPECT_FALSE(Matches("dsb://conventions", "dsb://convention"));
  EXPECT_FALSE(Matches("dsb://conventions", "dsb://conventions/x"));
}

TEST(MatchUriTemplate, ExtractsSimpleVariables) {
  EXPECT_EQ(Variables("dsb://components/{id}", "dsb://components/display-status-badge"),
            (UriVariables{{"id", "display-status-badge"}}));
  EXPECT_EQ(Variables("x://{kind}/items/{item_id}", "x://tools/items/7"),
            (UriVariables{{"item_id", "7"}, {"kind", "tools"}}));
}

TEST(MatchUriTemplate, EndsAVariableAtTheNextLiteral) {
  EXPECT_EQ(Variables("x://{name}.json", "x://card.json"), (UriVariables{{"name", "card"}}));
  EXPECT_FALSE(Matches("x://{name}.json", "x://card.json.bak"));
}

TEST(MatchUriTemplate, NeverCrossesASlashOrMatchesNothing) {
  EXPECT_FALSE(Matches("x://c/{id}", "x://c/a/b"));
  EXPECT_FALSE(Matches("x://c/{id}", "x://c/"));
  EXPECT_FALSE(Matches("x://{a}/b", "x:///b"));
}

TEST(MatchUriTemplate, PercentDecodesValues) {
  EXPECT_EQ(Variables("x://c/{id}", "x://c/a%2Fb%20c"), (UriVariables{{"id", "a/b c"}}));
  EXPECT_FALSE(Matches("x://c/{id}", "x://c/a%2"));
  EXPECT_FALSE(Matches("x://c/{id}", "x://c/%zz"));
  EXPECT_FALSE(Matches("x://c/{id}", "x://c/%"));
}

TEST(MatchUriTemplate, RefusesExpressionsBeyondLevelOne) {
  for (const std::string_view uri_template :
       {"x://{+path}", "x://{#frag}", "x://{id*}", "x://{id:3}", "x://{a}{b}", "x://{unclosed",
        "x://{}", "x://{.dot}"}) {
    EXPECT_FALSE(Matches(uri_template, "x://value")) << uri_template;
  }
}

}  // namespace
}  // namespace dsb::mcp
