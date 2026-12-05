#include "dsb/services/docs_markdown.h"

#include <string>

#include <gtest/gtest.h>

#include "support/fixture_storybook.h"
#include "support/golden.h"

namespace dsb::services {
namespace {

using dsb::testing::MatchesGolden;

class DocsMarkdownTest : public ::testing::Test {
 protected:
  // The component's docs; the test fails if they cannot be built.
  [[nodiscard]] std::string Docs(std::string_view id) const {
    const ComponentEntry* component = stories_.Get().FindComponent(id);
    if (component == nullptr) {
      ADD_FAILURE() << "no component " << id;
      return {};
    }
    Expected<std::string> docs = ComponentDocsMarkdown(*component);
    if (!docs) {
      ADD_FAILURE() << docs.error().ToString();
      return {};
    }
    return std::move(docs).value();
  }

  dsb::testing::FixtureStorybook stories_;
};

TEST_F(DocsMarkdownTest, DocumentsAComponentWithSeveralStories) {
  EXPECT_TRUE(MatchesGolden("services/status_badge.md", Docs("display-status-badge")));
}

TEST_F(DocsMarkdownTest, DocumentsNestedMembers) {
  EXPECT_TRUE(MatchesGolden("services/card.md", Docs("layout-card")));
}

TEST_F(DocsMarkdownTest, RefusesAComponentWithoutStories) {
  const ComponentEntry empty{.id = "x", .title = "X"};
  const Expected<std::string> docs = ComponentDocsMarkdown(empty);
  ASSERT_FALSE(docs);
  EXPECT_EQ(docs.error().code, ErrorCode::kInternal);
}

}  // namespace
}  // namespace dsb::services
